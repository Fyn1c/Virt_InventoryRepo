#include "server.h"

#include <condition_variable>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>

#include <boost/asio/post.hpp>
#include <boost/asio/thread_pool.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include "errors.h"
#include "product_routes.h"
#include "validation.h"

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;

namespace {
constexpr auto kReadTimeout = std::chrono::seconds(5);
constexpr auto kWriteTimeout = std::chrono::seconds(5);
constexpr std::size_t kMaxPending = 16;
constexpr std::size_t kHeaderLimit = 16384;
constexpr std::size_t kMaxStaticBytes = 16 * 1024 * 1024;

HttpResponse Invalid(const std::string& field, const std::string& message) {
  return ErrorResponse(ApiError::ValidationError({{field, message}}));
}

HttpResponse InternalError() {
  try {
    return ErrorResponse(ApiError::Internal());
  } catch (...) {
    // Last-resort constant, also covered by the response schema tests.
    return {500, "application/json; charset=utf-8",
            R"({"code":"internal_error","message":"Internal server error"})"};
  }
}

bool InsideRoot(const std::filesystem::path& file,
                const std::filesystem::path& root) {
  const auto relative = file.lexically_relative(root);
  return !relative.empty() && *relative.begin() != "..";
}

std::string MimeType(const std::filesystem::path& file) {
  const auto ext = file.extension();
  if (ext == ".html") return "text/html; charset=utf-8";
  if (ext == ".js" || ext == ".mjs") return "text/javascript";
  if (ext == ".css") return "text/css";
  if (ext == ".json") return "application/json";
  if (ext == ".svg") return "image/svg+xml";
  if (ext == ".png") return "image/png";
  if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
  if (ext == ".woff2") return "font/woff2";
  if (ext == ".ico") return "image/x-icon";
  return "application/octet-stream";
}

HttpResponse StaticFile(const std::string& path) {
  namespace fs = std::filesystem;
  const auto decoded = validation::DecodeUrl(path, false);
  if (!decoded || decoded->empty() || decoded->front() != '/' ||
      decoded->find('\\') != std::string::npos) {
    return Invalid("path", "Некорректный путь");
  }
  const fs::path relative(decoded->substr(1));
  if (relative.is_absolute()) return Invalid("path", "Некорректный путь");
  for (const auto& part : relative) {
    const auto name = part.string();
    if (!name.empty() && name.front() == '.') {
      return Invalid("path", "Некорректный путь");
    }
  }
  const char* env = std::getenv("STATIC_ROOT");
  const auto root = fs::weakly_canonical(fs::absolute(env ? env : "../frontend/dist"));
  auto file = fs::weakly_canonical(root / relative);
  if (!InsideRoot(file, root)) return ErrorResponse(ApiError::NotFound("Not Found"));
  if (!fs::is_regular_file(file)) {
    if (file.has_extension()) return ErrorResponse(ApiError::NotFound("Not Found"));
    file = fs::weakly_canonical(root / "index.html");
    if (!InsideRoot(file, root) || !fs::is_regular_file(file)) {
      return ErrorResponse(ApiError::NotFound("Not Found"));
    }
  }
  const auto size = fs::file_size(file);
  if (size > kMaxStaticBytes) return ErrorResponse(ApiError::NotFound("Not Found"));
  std::ifstream input(file, std::ios::binary);
  if (!input) return ErrorResponse(ApiError::NotFound("Not Found"));
  std::string body(static_cast<std::size_t>(size), '\0');
  if (size && !input.read(&body[0], static_cast<std::streamsize>(size))) {
    return ErrorResponse(ApiError::NotFound("Not Found"));
  }
  return {200, MimeType(file), std::move(body)};
}

bool JsonContentType(const http::request<http::string_body>& request) {
  if (request.count(http::field::content_type) != 1) return false;
  auto type = request[http::field::content_type];
  type = type.substr(0, type.find(';'));
  while (!type.empty() && (type.front() == ' ' || type.front() == '\t')) type.remove_prefix(1);
  while (!type.empty() && (type.back() == ' ' || type.back() == '\t')) type.remove_suffix(1);
  return beast::iequals(type, "application/json");
}

HttpResponse Route(DbPool& db, const http::request<http::string_body>& request) {
  const std::string target(request.target());
  if (target.empty() || target.front() != '/' ||
      target.size() > validation::kMaxTargetBytes || target.find('#') != std::string::npos) {
    return Invalid("path", "Некорректный или слишком длинный путь");
  }
  const auto qpos = target.find('?');
  std::string path = target.substr(0, qpos);
  const std::string query = qpos == std::string::npos ? "" : target.substr(qpos + 1);
  const bool api = path == "/api" || path.compare(0, 5, "/api/") == 0;
  if (api) path = path.substr(4);
  const auto method = request.method();
  const bool product_list = path == "/products" && method == http::verb::get;
  const bool known_path = path == "/products" || path == "/operations" ||
      path == "/statuses" || path.compare(0, 10, "/products/") == 0;
  if ((api || known_path) && !product_list && !query.empty()) {
    return Invalid("query", "Параметры не поддерживаются");
  }
  if (method == http::verb::post) {
    if (!JsonContentType(request)) return Invalid("body", "Content-Type должен быть application/json");
    if (request.count(http::field::content_encoding) > 1 ||
        (request.count(http::field::content_encoding) == 1 &&
         !beast::iequals(request[http::field::content_encoding], "identity"))) {
      return Invalid("body", "Сжатие тела запроса не поддерживается");
    }
  } else if (!request.body().empty()) {
    return Invalid("body", "Тело запроса не поддерживается");
  }
  if (path == "/statuses" && method == http::verb::get) return HandleGetStatuses();
  if (path == "/operations" && method == http::verb::get) return HandleListOperations(db);
  if (path == "/products") {
    if (method == http::verb::post) return HandleCreateProduct(db, request.body());
    if (product_list) {
      validation::ProductQuery params;
      const auto checked = validation::ValidateProductQuery(query, params);
      if (!checked.ok()) return ErrorResponse(ApiError::ValidationError(checked.errors));
      return HandleListProducts(db, params.search, params.sort);
    }
  }
  if (path.compare(0, 10, "/products/") == 0) {
    const auto tail = path.substr(10);
    const auto slash = tail.find('/');
    const auto id = validation::ParseId(tail.substr(0, slash));
    if (!id) return Invalid("id", "Некорректный ID товара");
    if (slash == std::string::npos) {
      if (method == http::verb::get) return HandleGetProduct(db, *id);
      if (method == http::verb::delete_) return HandleDeleteProduct(db, *id);
    } else if (tail.substr(slash) == "/operations" && method == http::verb::post) {
      return HandleCreateOperation(db, *id, request.body());
    }
  }
  if (!api && !known_path && method == http::verb::get) return StaticFile(path);
  return ErrorResponse(ApiError::NotFound("Not Found"));
}
}  // namespace

Server::Server(const std::string& address, unsigned short port, DbPool& db)
    : db_(db), address_(address), port_(port) {}

void Server::Run() {
  net::io_context accept_context;
  tcp::acceptor acceptor(accept_context, {net::ip::make_address(address_), port_});
  std::mutex mutex;
  std::condition_variable available;
  std::size_t pending = 0;
  net::thread_pool workers(4);
  std::cout << "Server started on " << address_ << ":" << port_ << "\n";
  while (true) {
    {
      std::unique_lock<std::mutex> lock(mutex);
      available.wait(lock, [&] { return pending < kMaxPending; });
    }
    // Each worker runs its own I/O context so Beast deadlines work with async I/O.
    auto context = std::make_shared<net::io_context>();
    tcp::socket socket(*context);
    boost::system::error_code ec;
    acceptor.accept(socket, ec);
    if (ec) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
      continue;
    }
    const auto deadline = std::chrono::steady_clock::now() + kReadTimeout;
    {
      std::lock_guard<std::mutex> lock(mutex);
      ++pending;
    }
    net::post(workers, [this, context, socket = std::move(socket), deadline,
                        &mutex, &available, &pending]() mutable {
      try {
        HandleSession(socket, deadline);
      } catch (...) {
        std::cerr << "Session error\n";
      }
      {
        std::lock_guard<std::mutex> lock(mutex);
        --pending;
      }
      available.notify_one();
    });
  }
}

void Server::HandleSession(tcp::socket& socket,
                           std::chrono::steady_clock::time_point deadline) {
  if (std::chrono::steady_clock::now() >= deadline) return;
  auto& context = static_cast<net::io_context&>(socket.get_executor().context());
  beast::tcp_stream stream(std::move(socket));
  boost::system::error_code ec;
  beast::flat_buffer buffer(validation::kMaxBodyBytes + kHeaderLimit);
  http::request_parser<http::string_body> parser;
  parser.body_limit(validation::kMaxBodyBytes);
  parser.header_limit(kHeaderLimit);
  stream.expires_at(deadline);
  http::async_read(stream, buffer, parser,
      [&](boost::system::error_code error, std::size_t) { ec = error; });
  context.run();
  context.restart();
  if (ec == http::error::end_of_stream || ec == beast::error::timeout ||
      ec == net::error::operation_aborted) return;
  HttpResponse response;
  unsigned version = 11;
  try {
    if (ec) {
      response = Invalid("body", "Некорректный HTTP-запрос или превышен лимит размера");
    } else {
      auto request = parser.release();
      version = request.version();
      response = Route(db_, request);
    }
  } catch (...) {
    std::cerr << "Request processing failed\n";
    response = InternalError();
  }
  http::response<http::string_body> result{
      static_cast<http::status>(response.status_code), version};
  result.set(http::field::server, "Warehouse-Backend");
  result.set(http::field::content_type, response.content_type);
  result.set("X-Content-Type-Options", "nosniff");
  result.set(http::field::cache_control, "no-store");
  result.keep_alive(false);
  result.body() = std::move(response.body);
  if (response.status_code != 204) result.prepare_payload();
  stream.expires_after(kWriteTimeout);
  http::async_write(stream, result,
      [&](boost::system::error_code error, std::size_t) { ec = error; });
  context.run();
  stream.socket().shutdown(tcp::socket::shutdown_send, ec);
}

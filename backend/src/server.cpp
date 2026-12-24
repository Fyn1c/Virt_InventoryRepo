#include "server.h"

#include <boost/asio/post.hpp>
#include <boost/asio/thread_pool.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>

#include "csv_parser.h"
#include "errors.h"
#include "import_routes.h"
#include "product_routes.h"
#include "request_budget.h"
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
        return {
            500, "application/json; charset=utf-8",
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
    if (ext == ".html") {
        return "text/html; charset=utf-8";
    }
    if (ext == ".js" || ext == ".mjs") {
        return "text/javascript";
    }
    if (ext == ".css") {
        return "text/css";
    }
    if (ext == ".json") {
        return "application/json";
    }
    if (ext == ".svg") {
        return "image/svg+xml";
    }
    if (ext == ".png") {
        return "image/png";
    }
    if (ext == ".jpg" || ext == ".jpeg") {
        return "image/jpeg";
    }
    if (ext == ".woff2") {
        return "font/woff2";
    }
    if (ext == ".ico") {
        return "image/x-icon";
    }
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
    if (relative.is_absolute()) {
        return Invalid("path", "Некорректный путь");
    }
    for (const auto& part : relative) {
        const auto name = part.string();
        if (!name.empty() && name.front() == '.') {
            return Invalid("path", "Некорректный путь");
        }
    }
    const bool index = *decoded == "/" || *decoded == "/index.html";
    const bool asset = decoded->compare(0, 8, "/assets/") == 0 ||
                       *decoded == "/favicon.ico" || *decoded == "/vite.svg";
    if (!index && !asset) {
        return ErrorResponse(ApiError::NotFound("Not Found"));
    }

    const char* env = std::getenv("STATIC_ROOT");
    const auto root =
        fs::weakly_canonical(fs::absolute(env ? env : "../frontend/dist"));
    auto file = root;
    const auto resource = index ? fs::path("index.html") : relative;
    for (const auto& part : resource) {
        file /= part;
        if (fs::is_symlink(file)) {
            return ErrorResponse(ApiError::NotFound("Not Found"));
        }
    }
    file = fs::weakly_canonical(file);
    if (!InsideRoot(file, root) || !fs::is_regular_file(file) ||
        (!index &&
         (MimeType(file) == "application/octet-stream" ||
          file.extension() == ".html" || file.extension() == ".json"))) {
        return ErrorResponse(ApiError::NotFound("Not Found"));
    }
    const auto size = fs::file_size(file);
    if (size > kMaxStaticBytes) {
        return ErrorResponse(ApiError::NotFound("Not Found"));
    }
    std::ifstream input(file, std::ios::binary);
    if (!input) {
        return ErrorResponse(ApiError::NotFound("Not Found"));
    }
    std::string body(static_cast<std::size_t>(size), '\0');
    if (size && !input.read(&body[0], static_cast<std::streamsize>(size))) {
        return ErrorResponse(ApiError::NotFound("Not Found"));
    }
    return {200, MimeType(file), std::move(body)};
}

beast::string_view TrimHeader(beast::string_view value) {
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
        value.remove_prefix(1);
    }
    while (!value.empty() && (value.back() == ' ' || value.back() == '\t')) {
        value.remove_suffix(1);
    }
    return value;
}

bool JsonContentType(const http::request<http::string_body>& request) {
    if (request.count(http::field::content_type) != 1) {
        return false;
    }
    const auto type = request[http::field::content_type];
    return beast::iequals(TrimHeader(type.substr(0, type.find(';'))),
                          "application/json");
}

bool CsvContentType(const http::request<http::string_body>& request) {
    if (request.count(http::field::content_type) != 1) {
        return false;
    }
    const auto type = request[http::field::content_type];
    const auto semicolon = type.find(';');
    if (!beast::iequals(TrimHeader(type.substr(0, semicolon)), "text/csv")) {
        return false;
    }
    if (semicolon == beast::string_view::npos) {
        return true;
    }
    const auto parameter = TrimHeader(type.substr(semicolon + 1));
    const auto equal = parameter.find('=');
    if (equal == beast::string_view::npos ||
        !beast::iequals(TrimHeader(parameter.substr(0, equal)), "charset")) {
        return false;
    }
    const auto charset = TrimHeader(parameter.substr(equal + 1));
    return beast::iequals(charset, "utf-8") ||
           beast::iequals(charset, "\"utf-8\"");
}

bool IsImportRequest(const http::request<http::string_body>& request) {
    return request.method() == http::verb::post &&
           (request.target() == "/products/import" ||
            request.target() == "/api/products/import");
}

bool BrowserWriteForbidden(const http::request<http::string_body>& request) {
    if (request.count("Sec-Fetch-Site") > 1 || request.count("Origin") > 1) {
        return true;
    }
    const bool fetch_metadata = request.count("Sec-Fetch-Site") != 0;
    if (fetch_metadata &&
        !beast::iequals(request["Sec-Fetch-Site"], "same-origin")) {
        return true;
    }
    if (!request.count("Origin")) {
        return false;
    }
    const std::string host(request[http::field::host]);
    const std::string origin(request["Origin"]);
    if (host.empty()) {
        return true;
    }
    for (const std::string scheme : {"http://", "https://"}) {
        const std::string prefix = scheme + host;
        if (origin == prefix) {
            return false;
        }
        if (fetch_metadata &&
            origin.compare(0, prefix.size() + 1, prefix + ":") == 0) {
            const std::string port = origin.substr(prefix.size() + 1);
            if (!port.empty() && port.size() <= 5 &&
                port.find_first_not_of("0123456789") == std::string::npos &&
                std::stoi(port) > 0 && std::stoi(port) <= 65535) {
                return false;
            }
        }
    }
    return true;
}

bool ReadOnly() {
    const char* mode = std::getenv("INVENTORY_READ_ONLY");
    return mode && std::string(mode) != "0";
}

HttpResponse Route(DbPool& db,
                   const http::request<http::string_body>& request) {
    const std::string target(request.target());
    if (target.empty() || target.front() != '/' ||
        target.size() > validation::kMaxTargetBytes ||
        target.find('#') != std::string::npos) {
        return Invalid("path", "Некорректный или слишком длинный путь");
    }
    const auto qpos = target.find('?');
    std::string path = target.substr(0, qpos);
    const std::string query =
        qpos == std::string::npos ? "" : target.substr(qpos + 1);
    if (path.find("//") != std::string::npos ||
        path.find_first_of("%\\") != std::string::npos ||
        path.find("/.") != std::string::npos) {
        return Invalid("path", "Некорректный путь");
    }
    const bool api = path == "/api" || path.compare(0, 5, "/api/") == 0;
    if (api) {
        path = path.substr(4);
    }
    const auto method = request.method();
    const bool write =
        method == http::verb::post || method == http::verb::delete_;
    if (method != http::verb::get && !write) {
        return ErrorResponse(ApiError::NotFound("Not Found"));
    }
    const auto hosts = request.count(http::field::host);
    if (hosts > 1 || (request.version() == 11 && hosts == 0) ||
        (hosts && request[http::field::host].empty()) ||
        request.count("X-HTTP-Method-Override") ||
        request.count("X-Method-Override") || request.count("X-Original-URL") ||
        request.count("X-Rewrite-URL") ||
        request.count(http::field::content_length) > 1 ||
        (request.count(http::field::content_length) &&
         request.count(http::field::transfer_encoding))) {
        return Invalid("headers", "Некорректные заголовки");
    }
    if (write && (ReadOnly() || BrowserWriteForbidden(request))) {
        return ErrorResponse({403, "forbidden", "Запись запрещена", {}});
    }
    static RequestBudget reads(150);
    static RequestBudget writes(60);
    if (!(write ? writes : reads).Take()) {
        return ErrorResponse(
            {429, "rate_limited", "Слишком много запросов", {}});
    }
    const bool product_list = path == "/products" && method == http::verb::get;
    const bool journal =
        method == http::verb::get &&
        (path == "/operations" || path == "/operations/export");
    const bool known_path = path == "/products" || path == "/operations" ||
                            path == "/statuses" ||
                            path.compare(0, 10, "/products/") == 0;
    if ((api || known_path) && !product_list && !journal && !query.empty()) {
        return Invalid("query", "Параметры не поддерживаются");
    }
    const bool import = IsImportRequest(request);
    if (path == "/products/import" && !import) {
        if (method == http::verb::post) {
            return Invalid("query", "Параметры не поддерживаются");
        }
        return ErrorResponse(ApiError::NotFound("Not Found"));
    }
    if (method == http::verb::post) {
        if (import ? !CsvContentType(request) : !JsonContentType(request)) {
            return Invalid(
                "body", import
                            ? "Content-Type должен быть text/csv; charset=utf-8"
                            : "Content-Type должен быть application/json");
        }
        if (request.count(http::field::content_encoding) > 1 ||
            (request.count(http::field::content_encoding) == 1 &&
             !beast::iequals(request[http::field::content_encoding],
                             "identity"))) {
            return Invalid("body", "Сжатие тела запроса не поддерживается");
        }
    } else if (!request.body().empty()) {
        return Invalid("body", "Тело запроса не поддерживается");
    }
    if (import) {
        return HandleImportProducts(db, request.body());
    }
    if (path == "/statuses" && method == http::verb::get) {
        return HandleGetStatuses();
    }
    if (journal) {
        return HandleListOperations(db, query, path == "/operations/export");
    }
    if (path == "/products") {
        if (method == http::verb::post) {
            return HandleCreateProduct(db, request.body());
        }
        if (product_list) {
            validation::ProductQuery params;
            const auto checked =
                validation::ValidateProductQuery(query, params);
            if (!checked.ok()) {
                return ErrorResponse(ApiError::ValidationError(checked.errors));
            }
            return HandleListProducts(db, params.search, params.sort);
        }
    }
    if (path.compare(0, 10, "/products/") == 0) {
        const auto tail = path.substr(10);
        const auto slash = tail.find('/');
        const auto id = validation::ParseId(tail.substr(0, slash));
        if (!id) {
            return Invalid("id", "Некорректный ID товара");
        }
        if (slash == std::string::npos) {
            if (method == http::verb::get) {
                return HandleGetProduct(db, *id);
            }
            if (method == http::verb::delete_) {
                return HandleDeleteProduct(db, *id);
            }
        } else if (tail.substr(slash) == "/operations" &&
                   method == http::verb::post) {
            return HandleCreateOperation(db, *id, request.body());
        }
    }
    if (!api && !known_path && method == http::verb::get) {
        return StaticFile(path);
    }
    return ErrorResponse(ApiError::NotFound("Not Found"));
}
}  

Server::Server(const std::string& address, unsigned short port, DbPool& db)
    : db_(db), address_(address), port_(port) {}

void Server::Run() {
    net::io_context accept_context;
    tcp::acceptor acceptor(accept_context,
                           {net::ip::make_address(address_), port_});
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
    if (std::chrono::steady_clock::now() >= deadline) {
        return;
    }
    auto& context =
        static_cast<net::io_context&>(socket.get_executor().context());
    beast::tcp_stream stream(std::move(socket));
    boost::system::error_code ec;
    beast::flat_buffer buffer(csv::kMaxBytes + kHeaderLimit);
    http::request_parser<http::string_body> parser;
    parser.body_limit(csv::kMaxBytes);
    parser.header_limit(kHeaderLimit);
    stream.expires_at(deadline);
    http::async_read_header(
        stream, buffer, parser,
        [&](boost::system::error_code error, std::size_t) { ec = error; });
    context.run();
    context.restart();
    bool invalid_header = false;
    if (!ec) {
        const auto limit = IsImportRequest(parser.get())
                               ? csv::kMaxBytes
                               : validation::kMaxBodyBytes;
        const auto length = parser.content_length();
        invalid_header = (length && *length > limit) ||
                         parser.get().count(http::field::expect) != 0;
        if (!invalid_header && !parser.is_done()) {
            parser.body_limit(limit);
            stream.expires_at(deadline);
            http::async_read(stream, buffer, parser,
                             [&](boost::system::error_code error, std::size_t) {
                                 ec = error;
                             });
            context.run();
            context.restart();
        }
    }
    if (ec == http::error::end_of_stream || ec == beast::error::timeout ||
        ec == net::error::operation_aborted) {
        return;
    }
    HttpResponse response;
    unsigned version = 11;
    try {
        if (ec || invalid_header) {
            response = Invalid(
                "body", "Некорректный HTTP-запрос или превышен лимит размера");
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
    result.set("X-Frame-Options", "DENY");
    result.set("Referrer-Policy", "no-referrer");
    result.set("Cross-Origin-Resource-Policy", "same-origin");
    result.set(
        "Content-Security-Policy",
        "default-src 'self'; object-src 'none'; base-uri 'none'; "
        "frame-ancestors 'none'; form-action 'self'; img-src 'self' data:; "
        "style-src 'self' 'unsafe-inline'");
    if (response.status_code == 429) {
        result.set("Retry-After", "1");
    }
    if (response.content_type == "text/csv; charset=utf-8") {
        result.set("Content-Disposition",
                   "attachment; filename=operations.csv");
    }
    result.set(http::field::content_type, response.content_type);
    result.set("X-Content-Type-Options", "nosniff");
    result.set(http::field::cache_control, "no-store");
    result.keep_alive(false);
    result.body() = std::move(response.body);
    if (response.status_code != 204) {
        result.prepare_payload();
    }
    stream.expires_after(kWriteTimeout);
    http::async_write(
        stream, result,
        [&](boost::system::error_code error, std::size_t) { ec = error; });
    context.run();
    stream.socket().shutdown(tcp::socket::shutdown_send, ec);
}

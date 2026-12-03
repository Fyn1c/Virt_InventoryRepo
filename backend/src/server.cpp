#include "server.h"

#include <boost/asio/post.hpp>
#include <boost/asio/thread_pool.hpp>
#include <charconv>
#include <condition_variable>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>

#include "errors.h"
#include "product_routes.h"
namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;
namespace {
HttpResponse error(const ApiError& e) {
    return {e.http_status, "application/json; charset=utf-8",
            e.to_json().dump()};
}
HttpResponse invalid(const std::string& field, const std::string& message) {
    return error(ApiError::validation_error({{field, message}}));
}
std::optional<int> parseId(const std::string& s) {
    int id = 0;
    auto r = std::from_chars(s.data(), s.data() + s.size(), id);
    if (r.ec != std::errc{} || r.ptr != s.data() + s.size() || id <= 0) {
        return {};
    }
    return id;
}
int hex(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}
std::optional<std::string> decode(const std::string& s, bool query) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '%') {
            if (i + 2 >= s.size()) {
                return {};
            }
            int a = hex(s[i + 1]), b = hex(s[i + 2]);
            if (a < 0 || b < 0) {
                return {};
            }
            c = static_cast<char>(a * 16 + b);
            i += 2;
        } else if (query && c == '+') {
            c = ' ';
        }
        if (c == '\0') {
            return {};
        }
        out += c;
    }
    try {
        nlohmann::json(out).dump();
    } catch (const nlohmann::json::exception&) {
        return {};
    }
    return out;
}
std::optional<std::string> param(const std::string& q, const std::string& key) {
    size_t pos = 0;
    while (pos < q.size()) {
        auto end = q.find('&', pos);
        auto item = q.substr(pos, end == std::string::npos ? end : end - pos);
        auto eq = item.find('=');
        if (item.substr(0, eq) == key) {
            return decode(eq == std::string::npos ? "" : item.substr(eq + 1),
                          true);
        }
        if (end == std::string::npos) {
            break;
        }
        pos = end + 1;
    }
    return std::string{};
}
HttpResponse staticFile(const std::string& path) {
    namespace fs = std::filesystem;
    auto decoded = decode(path, false);
    if (!decoded || decoded->empty() || decoded->front() != '/' ||
        decoded->find('\\') != std::string::npos) {
        return invalid("path", "Некорректный путь");
    }
    const char* env = std::getenv("STATIC_ROOT");
    auto root = fs::weakly_canonical(env ? env : "../frontend/dist");
    auto file = fs::weakly_canonical(root / decoded->substr(1));
    auto rel = file.lexically_relative(root);
    if (rel.empty() || *rel.begin() == "..") {
        return error(ApiError::not_found("Not Found"));
    }
    if (!fs::is_regular_file(file)) {
        if (file.has_extension()) {
            return error(ApiError::not_found("Not Found"));
        }
        file = fs::weakly_canonical(root / "index.html");
        rel = file.lexically_relative(root);
        if (rel.empty() || *rel.begin() == ".." || !fs::is_regular_file(file)) {
            return error(ApiError::not_found("Not Found"));
        }
    }
    auto ext = file.extension().string();
    std::string mime = "application/octet-stream";
    if (ext == ".html") {
        mime = "text/html; charset=utf-8";
    } else if (ext == ".js" || ext == ".mjs") {
        mime = "text/javascript";
    } else if (ext == ".css") {
        mime = "text/css";
    } else if (ext == ".json") {
        mime = "application/json";
    } else if (ext == ".svg") {
        mime = "image/svg+xml";
    } else if (ext == ".png") {
        mime = "image/png";
    } else if (ext == ".jpg" || ext == ".jpeg") {
        mime = "image/jpeg";
    } else if (ext == ".woff2") {
        mime = "font/woff2";
    } else if (ext == ".ico") {
        mime = "image/x-icon";
    }
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        return error(ApiError::not_found("Not Found"));
    }
    return {200, mime, std::string(std::istreambuf_iterator<char>(in), {})};
}
HttpResponse route(DbPool& db, const http::request<http::string_body>& req) {
    std::string target(req.target());
    auto qpos = target.find('?');
    auto path = target.substr(0, qpos);
    auto query =
        qpos == std::string::npos ? std::string{} : target.substr(qpos + 1);
    bool api = path == "/api" || path.rfind("/api/", 0) == 0;
    if (api) {
        path = path.substr(4);
    }
    auto method = req.method();
    if (method == http::verb::post) {
        std::string ct(req[http::field::content_type]);
        ct = ct.substr(0, ct.find(';'));
        if (ct != "application/json") {
            return invalid("body", "Content-Type должен быть application/json");
        }
    }
    if (path == "/statuses" && method == http::verb::get) {
        return handle_get_statuses();
    }
    if (path == "/operations" && method == http::verb::get) {
        return handle_list_operations(db);
    }
    if (path == "/products") {
        if (method == http::verb::post) {
            return handle_create_product(db, req.body());
        }
        if (method == http::verb::get) {
            auto search = param(query, "search"), sort = param(query, "sort");
            if (!search || !sort) {
                return invalid("query", "Некорректные параметры");
            }
            return handle_list_products(db, *search, *sort);
        }
    }
    if (path.rfind("/products/", 0) == 0) {
        auto tail = path.substr(10);
        auto slash = tail.find('/');
        auto id = parseId(tail.substr(0, slash));
        if (!id) {
            return invalid("id", "Некорректный ID товара");
        }
        if (slash == std::string::npos) {
            if (method == http::verb::get) {
                return handle_get_product(db, *id);
            }
            if (method == http::verb::delete_) {
                return handle_delete_product(db, *id);
            }
        } else if (tail.substr(slash) == "/operations" &&
                   method == http::verb::post) {
            return handle_create_operation(db, *id, req.body());
        }
    }
    if (!api && method == http::verb::get && path != "/products" &&
        path != "/operations" && path != "/statuses" &&
        path.rfind("/products/", 0) != 0) {
        return staticFile(path);
    }
    return error(ApiError::not_found("Not Found"));
}
}  
Server::Server(const std::string& address, unsigned short port, DbPool& db)
    : db_(db), address_(address), port_(port) {}
void Server::run() {
    net::io_context ioc;
    tcp::acceptor acceptor(ioc, {net::ip::make_address(address_), port_});
    std::mutex mutex;
    std::condition_variable cv;
    size_t pending = 0;
    net::thread_pool workers(4);
    std::cout << "Server started on " << address_ << ":" << port_ << "\n";
    while (true) {
        {
            std::unique_lock<std::mutex> lock(mutex);
            cv.wait(lock, [&] { return pending < 16; });
        }
        tcp::socket socket(ioc);
        acceptor.accept(socket);
        {
            std::lock_guard<std::mutex> lock(mutex);
            ++pending;
        }
        net::post(workers, [this, s = std::move(socket), &mutex, &cv,
                            &pending]() mutable {
            try {
                handle_session(s);
            } catch (const std::exception& e) {
                std::cerr << "Session error: " << e.what() << "\n";
            } catch (...) {
                std::cerr << "Session error\n";
            }
            {
                std::lock_guard<std::mutex> lock(mutex);
                --pending;
            }
            cv.notify_one();
        });
    }
}
void Server::handle_session(tcp::socket& socket) {
    boost::system::error_code ec;
    beast::flat_buffer buffer;
    http::request_parser<http::string_body> parser;
    parser.body_limit(65536);
    parser.header_limit(16384);
    http::read(socket, buffer, parser, ec);
    if (ec == http::error::end_of_stream) {
        return;
    }
    HttpResponse response;
    unsigned version = 11;
    if (ec) {
        response = invalid(
            "body", "Некорректный HTTP-запрос или превышен лимит размера");
    } else {
        auto req = parser.release();
        version = req.version();
        try {
            response = route(db_, req);
        } catch (const std::exception& e) {
            std::cerr << "Request error: " << e.what() << "\n";
            response = error(ApiError::internal("Внутренняя ошибка сервера"));
        } catch (...) {
            response = error(ApiError::internal("Внутренняя ошибка сервера"));
        }
    }
    http::response<http::string_body> result{
        static_cast<http::status>(response.status_code), version};
    result.set(http::field::server, "Warehouse-Backend");
    result.set(http::field::content_type, response.content_type);
    result.keep_alive(false);
    result.body() = response.body;
    if (response.status_code != 204) {
        result.prepare_payload();
    }
    http::write(socket, result, ec);
    socket.shutdown(tcp::socket::shutdown_send, ec);
}

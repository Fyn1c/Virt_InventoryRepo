#pragma once

#include <cstdlib>
#include <stdexcept>
#include <string>

struct Config {
    std::string host = "0.0.0.0";
    unsigned short port = 8080;
    std::string db_host = "localhost";
    std::string db_port = "5432";
    std::string db_name = "postgres";
    std::string db_user = "postgres";
    std::string db_password;

    static Config FromEnv() {
        Config config;
        if (const char* value = std::getenv("PORT")) {
            std::size_t end = 0;
            const std::string text = value;
            const int port = std::stoi(text, &end);
            if (end != text.size() || port < 1 || port > 65535) {
                throw std::runtime_error("Invalid PORT");
            }
            config.port = static_cast<unsigned short>(port);
        }
        if (const char* v = std::getenv("DB_HOST")) {
            config.db_host = v;
        }
        if (const char* v = std::getenv("DB_PORT")) {
            config.db_port = v;
        }
        if (const char* v = std::getenv("DB_NAME")) {
            config.db_name = v;
        }
        if (const char* v = std::getenv("DB_USER")) {
            config.db_user = v;
        }
        if (const char* v = std::getenv("DB_PASSWORD")) {
            config.db_password = v;
        }
        if (config.db_password.empty()) {
            throw std::runtime_error("DB_PASSWORD is required");
        }
        return config;
    }

    static std::string Quote(const std::string& value) {
        std::string result = "'";
        for (char c : value) {
            if (c == '\'' || c == '\\') {
                result += '\\';
            }
            result += c;
        }
        return result + "'";
    }

    std::string DbConnectionString() const {
        return "host=" + Quote(db_host) + " port=" + Quote(db_port) +
               " dbname=" + Quote(db_name) + " user=" + Quote(db_user) +
               " password=" + Quote(db_password) + " connect_timeout=5" +
               " client_encoding=UTF8 options='-c statement_timeout=5000 "
               "-c lock_timeout=3000 -c "
               "idle_in_transaction_session_timeout=10000'";
    }
};

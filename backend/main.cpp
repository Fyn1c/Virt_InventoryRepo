#include <chrono>
#include <iostream>
#include <memory>
#include <thread>

#include "config.h"
#include "data_base_pool.h"
#include "server.h"

int main() {
    Config config;
    try {
        config = Config::FromEnv();
    } catch (const std::exception&) {
        std::cerr
            << "Invalid configuration. Check PORT and non-empty DB_PASSWORD.\n";
        return 1;
    }

    std::unique_ptr<DbPool> db;
    for (int attempt = 1; attempt <= 15; ++attempt) {
        try {
            db = std::make_unique<DbPool>(config.DbConnectionString(), 4);
            break;
        } catch (const std::runtime_error&) {
            std::cerr << "PostgreSQL connection failed (" << attempt << "/15). "
                      << "Check DB_HOST, DB_PORT, DB_NAME, DB_USER and "
                         "DB_PASSWORD.\n";
            if (attempt == 15) {
                return 1;
            }
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }
    try {
        Server server(config.host, config.port, *db);
        server.Run();
    } catch (const std::exception&) {
        std::cerr << "HTTP server failed. Check port " << config.port << ".\n";
        return 1;
    }
}

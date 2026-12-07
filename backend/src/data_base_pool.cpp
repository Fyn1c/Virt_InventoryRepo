#include "../include/data_base_pool.h"

#include <functional>

DbPool::DbPool(const std::string& conn_str, size_t pool_size) {
    if (!pool_size) {
        throw std::invalid_argument("Empty DB pool");
    }
    pool_.reserve(pool_size);
    try {
        for (size_t i = 0; i < pool_size; ++i) {
            PGconn* conn = PQconnectdb(conn_str.c_str());
            if (!conn || PQstatus(conn) != CONNECTION_OK) {
                if (conn) {
                    PQfinish(conn);
                }
                throw std::runtime_error("DB connection failed");
            }
            pool_.push_back(conn);
        }
    } catch (...) {
        for (auto* conn : pool_) {
            PQfinish(conn);
        }
        throw;
    }
    std::cout << "DbPool created with " << pool_size << " connections\n";
}

DbPool::~DbPool() {
    for (PGconn* conn : pool_) {
        PQfinish(conn);
    }
}

PGconn* DbPool::acquire() {
    std::unique_lock<std::mutex> lock(mutex_);
    available_.wait(lock, [&] { return !pool_.empty(); });
    PGconn* conn = pool_.back();
    pool_.pop_back();
    lock.unlock();
    if (PQstatus(conn) != CONNECTION_OK ||
        PQtransactionStatus(conn) != PQTRANS_IDLE) {
        PQreset(conn);
    }
    if (PQstatus(conn) != CONNECTION_OK) {
        release(conn);
        throw std::runtime_error("DB connection unavailable");
    }
    return conn;
}

void DbPool::release(PGconn* conn) {
    std::lock_guard<std::mutex> lock(mutex_);
    pool_.push_back(conn);
    available_.notify_one();
}

PgResult DbPool::execParams(const std::string& sql,
                            const std::vector<std::string>& params) {
    PGconn* conn = acquire();
    struct Guard {
        DbPool* pool;
        PGconn* conn;
        ~Guard() { pool->release(conn); }
    } guard{this, conn};
    return execParamsTx(conn, sql, params);
}

PgResult DbPool::execParamsTx(PGconn* conn, const std::string& sql,
                              const std::vector<std::string>& params) {
    std::vector<const char*> param_values;
    param_values.reserve(params.size());
    for (const auto& p : params) {
        param_values.push_back(p.c_str());
    }

    PGresult* res = PQexecParams(conn, sql.c_str(), params.size(), nullptr,
                                 param_values.data(), nullptr, nullptr, 0);
    return PgResult(res);
}

bool DbPool::execTransaction(const std::function<void(PGconn*)>& fn) {
    PGconn* conn = acquire();

    struct Releaser {
        DbPool* pool;
        PGconn* conn;

        ~Releaser() { pool->release(conn); }
    } releaser{this, conn};

    auto exec = [&](const std::string& sql) {
        auto r = execParamsTx(conn, sql, {});

        if (!r.is_command_ok()) {
            throw std::runtime_error(std::string("tx exec failed: ") +
                                     PQerrorMessage(conn));
        }
    };

    try {
        exec("BEGIN ISOLATION LEVEL READ COMMITTED");

        fn(conn);

        exec("COMMIT");

        return true;
    } catch (...) {
        auto r = execParamsTx(conn, "ROLLBACK", {});

        if (!r.is_command_ok()) {
            std::cerr << "ROLLBACK failed: " << PQerrorMessage(conn) << "\n";
        }

        throw;
    }
}
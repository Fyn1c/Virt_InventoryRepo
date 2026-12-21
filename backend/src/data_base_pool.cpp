#include "data_base_pool.h"

#include <iostream>
#include <stdexcept>

namespace {
struct ConnectionGuard {
    DbPool* pool;
    PGconn* conn;
    ConnectionGuard(DbPool* p, PGconn* c) : pool(p), conn(c) {}
    ConnectionGuard(const ConnectionGuard&) = delete;
    ConnectionGuard& operator=(const ConnectionGuard&) = delete;
    ~ConnectionGuard() { pool->Release(conn); }
};

void IgnoreNotice(void*, const char*) {}
}  // namespace

DbPool::DbPool(const std::string& conn_str, std::size_t pool_size) {
    if (pool_size == 0) {
        throw std::invalid_argument("Empty DB pool");
    }
    pool_.reserve(pool_size);
    try {
        for (std::size_t i = 0; i < pool_size; ++i) {
            PGconn* conn = PQconnectdb(conn_str.c_str());
            if (!conn || PQstatus(conn) != CONNECTION_OK) {
                if (conn) {
                    PQfinish(conn);
                }
                throw std::runtime_error("DB connection failed");
            }
            PQsetNoticeProcessor(conn, IgnoreNotice, nullptr);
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
    for (auto* conn : pool_) {
        PQfinish(conn);
    }
}

PGconn* DbPool::Acquire() {
    std::unique_lock<std::mutex> lock(mutex_);
    available_.wait(lock, [&] { return !pool_.empty(); });
    PGconn* conn = pool_.back();
    pool_.pop_back();
    lock.unlock();
    if (PQstatus(conn) != CONNECTION_OK ||
        PQtransactionStatus(conn) != PQTRANS_IDLE) {
        PQreset(conn);
    }
    if (PQstatus(conn) != CONNECTION_OK ||
        PQtransactionStatus(conn) != PQTRANS_IDLE) {
        PQfinish(conn);
        throw std::runtime_error("DB connection unavailable");
    }
    return conn;
}

void DbPool::Release(PGconn* conn) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pool_.push_back(conn);
    }
    available_.notify_one();
}

PgResult DbPool::ExecParams(const std::string& sql,
                            const std::vector<std::string>& params) {
    PGconn* conn = Acquire();
    ConnectionGuard guard(this, conn);
    return ExecParamsTx(conn, sql, params);
}

PgResult DbPool::ExecParamsTx(PGconn* conn, const std::string& sql,
                              const std::vector<std::string>& params) {
    std::vector<const char*> values;
    values.reserve(params.size());
    for (const auto& param : params) {
        if (param.find('\0') != std::string::npos) {
            throw std::invalid_argument("NUL in SQL parameter");
        }
        values.push_back(param.c_str());
    }
    return PgResult(PQexecParams(conn, sql.c_str(),
                                 static_cast<int>(values.size()), nullptr,
                                 values.data(), nullptr, nullptr, 0));
}

bool DbPool::ExecTransaction(const std::function<void(PGconn*)>& fn) {
    PGconn* conn = Acquire();
    ConnectionGuard guard(this, conn);
    auto execute = [&](const std::string& sql) {
        auto result = ExecParamsTx(conn, sql, {});
        if (!result.is_command_ok()) {
            throw std::runtime_error("Transaction command failed");
        }
    };
    try {
        execute("BEGIN ISOLATION LEVEL READ COMMITTED");
        fn(conn);
        execute("COMMIT");
        return true;
    } catch (...) {
        PgResult rollback(PQexec(conn, "ROLLBACK"));
        if (!rollback.is_command_ok()) {
            std::cerr << "ROLLBACK failed\n";
            PQreset(conn);
        }
        throw;
    }
}
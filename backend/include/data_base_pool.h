#pragma once

#include <libpq-fe.h>

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

class PgResult {
   public:
    explicit PgResult(PGresult* result) : result_(result) {}
    ~PgResult() {
        if (result_) {
            PQclear(result_);
        }
    }
    PgResult(const PgResult&) = delete;
    PgResult& operator=(const PgResult&) = delete;
    PgResult(PgResult&& other) noexcept : result_(other.result_) {
        other.result_ = nullptr;
    }
    PgResult& operator=(PgResult&& other) noexcept {
        if (this != &other) {
            if (result_) {
                PQclear(result_);
            }
            result_ = other.result_;
            other.result_ = nullptr;
        }
        return *this;
    }
    PGresult* get() const { return result_; }
    explicit operator bool() const { return result_ != nullptr; }
    bool is_ok() const {
        return result_ && PQresultStatus(result_) == PGRES_TUPLES_OK;
    }
    bool is_command_ok() const {
        return result_ && PQresultStatus(result_) == PGRES_COMMAND_OK;
    }

   private:
    PGresult* result_;
};

class DbPool {
   public:
    DbPool(const std::string& conn_str, std::size_t pool_size = 4);
    ~DbPool();
    DbPool(const DbPool&) = delete;
    DbPool& operator=(const DbPool&) = delete;

    PgResult ExecParams(const std::string& sql,
                        const std::vector<std::string>& params);
    void Release(PGconn* conn);
    bool ExecTransaction(const std::function<void(PGconn*)>& fn);
    static PgResult ExecParamsTx(PGconn* conn, const std::string& sql,
                                 const std::vector<std::string>& params);

   private:
    PGconn* Acquire();
    std::vector<PGconn*> pool_;
    std::mutex mutex_;
    std::condition_variable available_;
};
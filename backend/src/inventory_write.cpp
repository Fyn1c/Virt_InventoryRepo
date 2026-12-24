#include "inventory_write.h"

#include <stdexcept>

#include "sql_queries.hpp"
#include "validation.h"

namespace inventory {

void LockProductNames(PGconn* conn) {
    auto lock = DbPool::ExecParamsTx(conn, sql_queries::product_names_lock, {});
    if (!lock.is_command_ok()) {
        throw std::runtime_error("Product name lock failed");
    }
}

PgResult FindByName(PGconn* conn, const std::string& name) {
    auto result =
        DbPool::ExecParamsTx(conn, sql_queries::product_find_name, {name});
    if (!result.is_ok()) {
        throw std::runtime_error("Product lookup failed");
    }
    return result;
}

PgResult CreateProduct(PGconn* conn, const std::string& name) {
    auto result = DbPool::ExecParamsTx(
        conn, sql_queries::product_create,
        {name, db_mapping::StatusToDb(db_mapping::ProductStatus::OnWarehouse)});
    if (!result.is_ok() || PQntuples(result.get()) != 1) {
        throw std::runtime_error("Product insert failed");
    }
    return result;
}

std::int64_t ComputeStock(PGconn* conn, const std::string& id) {
    auto result = DbPool::ExecParamsTx(conn, sql_queries::product_stock, {id});
    if (!result.is_ok() || PQntuples(result.get()) != 1) {
        throw std::runtime_error("Stock query failed");
    }
    const auto stock = std::stoll(PQgetvalue(result.get(), 0, 0));
    if (stock < 0 || stock > validation::kMaxSafeInteger) {
        throw std::runtime_error("Invalid stored stock");
    }
    return stock;
}

std::optional<std::string> IncomeStatus(const std::string& old_status,
                                        std::int64_t stock,
                                        std::int64_t quantity) {
    const auto status = db_mapping::StatusFromDb(old_status);
    if (quantity <= 0 || quantity > validation::kMaxStock || stock < 0 ||
        stock > validation::kMaxStock ||
        quantity > validation::kMaxStock - stock) {
        return std::nullopt;
    }
    if (stock == 0 && status == db_mapping::ProductStatus::Given) {
        return db_mapping::StatusToDb(db_mapping::ProductStatus::OnWarehouse);
    }
    return old_status;
}

}  

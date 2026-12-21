#include "operations_routes.hpp"

#include <stdexcept>

#include "errors.h"
#include "operation_json.h"
#include "sql_queries.hpp"
#include "validation.h"

namespace {
using nlohmann::json;
using validation::ResponseContract;
struct MissingProduct {};
struct InsufficientStock {};
struct StockLimit {};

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
}  

HttpResponse HandleCreateOperation(DbPool& db, int product_id,
                                   const std::string& raw_body) {
    const auto body = validation::ParseBody(raw_body);
    if (!body) {
        return ErrorResponse(
            ApiError::ValidationError({{"body", "Некорректный JSON"}}));
    }
    const auto checked = validation::ValidateOperationCreate(*body);
    if (!checked.result.ok()) {
        return ErrorResponse(ApiError::ValidationError(checked.result.errors));
    }
    const auto& request = checked.request;
    HttpResponse response;
    try {
        db.ExecTransaction([&](PGconn* conn) {
            const std::string id = std::to_string(product_id);
            auto lock =
                DbPool::ExecParamsTx(conn, sql_queries::product_lock, {id});
            if (!lock.is_ok()) {
                throw std::runtime_error("Product lock failed");
            }
            if (PQntuples(lock.get()) == 0) {
                throw MissingProduct{};
            }
            const std::string old_status = PQgetvalue(lock.get(), 0, 0);
            db_mapping::StatusFromDb(old_status);
            const auto stock = ComputeStock(conn, id);
            std::string type;
            std::string from;
            std::string to;
            switch (request.type) {
                case validation::OperationType::Income:
                    if (request.quantity >
                        validation::kMaxSafeInteger - stock) {
                        throw StockLimit{};
                    }
                    type = "in";
                    to = old_status;
                    if (stock == 0 && db_mapping::StatusFromDb(old_status) ==
                                          db_mapping::ProductStatus::Given) {
                        to = db_mapping::StatusToDb(
                            db_mapping::ProductStatus::OnWarehouse);
                    }
                    break;
                case validation::OperationType::Expense:
                    if (request.quantity > stock) {
                        throw InsufficientStock{};
                    }
                    type = "out";
                    from = old_status;
                    to = db_mapping::StatusToDb(
                        stock - request.quantity == 0
                            ? db_mapping::ProductStatus::Given
                            : db_mapping::ProductStatus::OnWarehouse);
                    break;
                case validation::OperationType::Move:
                    type = "move";
                    from = old_status;
                    to = db_mapping::StatusToDb(*request.target_status);
                    break;
            }
            if (to != old_status) {
                auto update = DbPool::ExecParamsTx(
                    conn, sql_queries::product_status, {to, id});
                if (!update.is_command_ok()) {
                    throw std::runtime_error("Status update failed");
                }
            }
            auto insert = DbPool::ExecParamsTx(
                conn, sql_queries::operation_create,
                {id, type, std::to_string(request.quantity), from, to});
            if (!insert.is_ok() || PQntuples(insert.get()) != 1) {
                throw std::runtime_error("Operation insert failed");
            }
            response = JsonResponse(201, OperationJson(insert.get()),
                                    ResponseContract::Operation);
        });
    } catch (const MissingProduct&) {
        return ErrorResponse(ApiError::NotFound("Товар не найден"));
    } catch (const InsufficientStock&) {
        return ErrorResponse(ApiError::InsufficientStock(
            "Недостаточно товара на складе для списания"));
    } catch (const StockLimit&) {
        return ErrorResponse(ApiError::ValidationError(
            {{"quantity", "Превышен допустимый остаток"}}));
    }
    return response;
}

HttpResponse HandleListOperations(DbPool& db) {
    auto result = db.ExecParams(sql_queries::operations_list, {});
    if (!result.is_ok()) {
        return ErrorResponse(ApiError::Internal());
    }
    json operations = json::array();
    for (int i = 0; i < PQntuples(result.get()); ++i) {
        operations.push_back(OperationJson(result.get(), i));
    }
    return JsonResponse(200, operations, ResponseContract::OperationList);
}

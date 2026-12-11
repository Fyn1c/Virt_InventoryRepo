#include "operations_routes.hpp"

#include <stdexcept>

#include "errors.h"
#include "operation_json.h"
#include "sql_queries.hpp"
using nlohmann::json;
namespace {
HttpResponse from_error(const ApiError& e) {
    return {e.http_status, "application/json; charset=utf-8",
            e.to_json().dump()};
}
struct MissingProduct {};
struct InsufficientStock {};
std::int64_t computeStockOn(PGconn* conn, int id) {
    auto r = DbPool::execParamsTx(conn, sql_queries::product_stock,
                                  {std::to_string(id)});
    if (!r.is_ok() || PQntuples(r.get()) != 1) {
        throw std::runtime_error("stock query failed");
    }
    return std::stoll(PQgetvalue(r.get(), 0, 0));
}
}  // namespace

HttpResponse handle_create_operation(DbPool& db, int product_id,
                                     const std::string& raw_body) {
    auto body = json::parse(raw_body, nullptr, false);
    if (body.is_discarded()) {
        return from_error(
            ApiError::validation_error({{"body", "Некорректный JSON"}}));
    }
    auto v = validation::validateOperationCreate(body);
    if (!v.result.ok()) {
        return from_error(ApiError::validation_error(v.result.errors));
    }
    const auto& req = v.request;
    std::string result;
    try {
        db.execTransaction([&](PGconn* conn) {
            const auto id = std::to_string(product_id);
            auto lock =
                DbPool::execParamsTx(conn, sql_queries::product_lock, {id});
            if (!lock.is_ok()) {
                throw std::runtime_error("product lock failed");
            }
            if (PQntuples(lock.get()) == 0) {
                throw MissingProduct{};
            }
            const std::string old = PQgetvalue(lock.get(), 0, 0);
            const bool move = req.type == validation::OperationType::Move;
            const bool expense = req.type == validation::OperationType::Expense;
            if (expense && req.quantity > computeStockOn(conn, product_id)) {
                throw InsufficientStock{};
            }
            const std::string target =
                move ? db_mapping::statusToDb(*req.targetStatus) : "";
            if (move) {
                auto upd = DbPool::execParamsTx(
                    conn, sql_queries::product_status, {target, id});
                if (!upd.is_command_ok()) {
                    throw std::runtime_error("update failed");
                }
            }
            auto ins = DbPool::execParamsTx(
                conn, sql_queries::operation_create,
                {id,
                 move      ? "move"
                 : expense ? "out"
                           : "in",
                 std::to_string(req.quantity), (move || expense) ? old : "",
                 move ? target : (expense ? "" : old)});
            if (!ins.is_ok() || PQntuples(ins.get()) != 1) {
                throw std::runtime_error("insert failed");
            }
            result = validation::checkedDump(
                operationJson(ins.get()),
                validation::ResponseContract::Operation);
        });
    } catch (const MissingProduct&) {
        return from_error(ApiError::not_found("Товар не найден"));
    } catch (const InsufficientStock&) {
        return from_error(ApiError::insufficient_stock(
            "Недостаточно товара на складе для списания"));
    }
    return {201, "application/json; charset=utf-8", result};
}
HttpResponse handle_list_operations(DbPool& db) {
    auto r = db.execParams(sql_queries::operations_list, {});
    if (!r.is_ok()) {
        return from_error(ApiError::internal("DB query error"));
    }
    json arr = json::array();
    for (int i = 0; i < PQntuples(r.get()); ++i) {
        arr.push_back(operationJson(r.get(), i));
    }
    return {200, "application/json; charset=utf-8",
            validation::checkedDump(
                arr, validation::ResponseContract::OperationList)};
}

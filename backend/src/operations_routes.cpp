#include "operations_routes.hpp"

#include <stdexcept>

#include "errors.h"
#include "operation_json.h"
using nlohmann::json;
namespace {
HttpResponse from_error(const ApiError& e) {
    return {e.http_status, "application/json; charset=utf-8",
            e.to_json().dump()};
}
struct MissingProduct {};
struct InsufficientStock {};
std::int64_t computeStockOn(PGconn* conn, int id) {
    auto r = DbPool::execParamsTx(
        conn,
        std::string("SELECT ") + db_mapping::stock +
            " FROM test_operations o WHERE o.product_id=$1",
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
    json result;
    try {
        db.execTransaction([&](PGconn* conn) {
            const auto id = std::to_string(product_id);
            auto lock = DbPool::execParamsTx(
                conn, "SELECT status FROM test_products WHERE id=$1 FOR UPDATE",
                {id});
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
                    conn, "UPDATE test_products SET status=$1 WHERE id=$2",
                    {target, id});
                if (!upd.is_command_ok()) {
                    throw std::runtime_error("update failed");
                }
            }
            auto ins = DbPool::execParamsTx(
                conn,
                "INSERT INTO "
                "test_operations(product_id,type,quantity,from_status,to_"
                "status) VALUES ($1,$2,$3,NULLIF($4,''),NULLIF($5,'')) "
                "RETURNING id,product_id,(SELECT name FROM test_products WHERE "
                "id=$1),type,quantity,to_status,"
                "to_char(created_at AT TIME ZONE "
                "'UTC','YYYY-MM-DD\"T\"HH24:MI:SS.US\"Z\"'),from_status",
                {id,
                 move      ? "move"
                 : expense ? "out"
                           : "in",
                 std::to_string(req.quantity), move ? old : "", target});
            if (!ins.is_ok() || PQntuples(ins.get()) != 1) {
                throw std::runtime_error("insert failed");
            }
            result = operationJson(ins.get());
        });
    } catch (const MissingProduct&) {
        return from_error(ApiError::not_found("Товар не найден"));
    } catch (const InsufficientStock&) {
        return from_error(ApiError::insufficient_stock(
            "Недостаточно товара на складе для списания"));
    }
    return {201, "application/json; charset=utf-8", result.dump()};
}
HttpResponse handle_list_operations(DbPool& db) {
    auto r = db.execParams(
        "SELECT o.id,o.product_id,p.name,o.type,o.quantity,o.to_status,"
        "to_char(o.created_at AT TIME ZONE "
        "'UTC','YYYY-MM-DD\"T\"HH24:MI:SS.US\"Z\"'),o.from_status "
        "FROM test_operations o JOIN test_products p ON p.id=o.product_id "
        "ORDER BY o.created_at DESC,o.id DESC",
        {});
    if (!r.is_ok()) {
        return from_error(ApiError::internal("DB query error"));
    }
    json arr = json::array();
    for (int i = 0; i < PQntuples(r.get()); ++i) {
        arr.push_back(operationJson(r.get(), i));
    }
    return {200, "application/json; charset=utf-8", arr.dump()};
}

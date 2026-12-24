#include "product_routes.h"

#include <nlohmann/json.hpp>
#include <stdexcept>

#include "errors.h"
#include "inventory_write.h"
#include "operation_json.h"
#include "sql_queries.hpp"
#include "validation.h"

namespace {
using nlohmann::json;
using validation::ResponseContract;

json ProductJson(PGresult* result, int row, std::int64_t stock) {
    const int status = db_mapping::StatusId(PQgetvalue(result, row, 2));
    return {{"id", std::stoi(PQgetvalue(result, row, 0))},
            {"name", PQgetvalue(result, row, 1)},
            {"status", status},
            {"createdAt", PQgetvalue(result, row, 3)},
            {"stock", stock},
            {"remains", stock},
            {"actions", ""},
            {"statusId", status}};
}
}  

HttpResponse HandleListProducts(DbPool& db, const std::string& search,
                                const std::string& sort) {
    const auto checked = validation::ValidateSearch(search, sort);
    if (!checked.ok()) {
        return ErrorResponse(ApiError::ValidationError(checked.errors));
    }
    auto result = db.ExecParams(sql_queries::products_list, {search, sort});
    if (!result.is_ok()) {
        return ErrorResponse(ApiError::Internal());
    }
    json products = json::array();
    for (int i = 0; i < PQntuples(result.get()); ++i) {
        products.push_back(ProductJson(
            result.get(), i, std::stoll(PQgetvalue(result.get(), i, 4))));
    }
    return JsonResponse(200, products, ResponseContract::ProductList);
}

HttpResponse HandleGetProduct(DbPool& db, int product_id) {
    HttpResponse response;
    const std::string id = std::to_string(product_id);
    db.ExecTransaction([&](PGconn* conn) {
        auto snapshot = DbPool::ExecParamsTx(conn, sql_queries::snapshot, {});
        if (!snapshot.is_command_ok()) {
            throw std::runtime_error("Snapshot failed");
        }
        auto result =
            DbPool::ExecParamsTx(conn, sql_queries::product_get, {id});
        if (!result.is_ok()) {
            throw std::runtime_error("Product query failed");
        }
        if (PQntuples(result.get()) == 0) {
            response = ErrorResponse(ApiError::NotFound("Товар не найден"));
            return;
        }
        json product = ProductJson(result.get(), 0,
                                   std::stoll(PQgetvalue(result.get(), 0, 4)));
        auto operations =
            DbPool::ExecParamsTx(conn, sql_queries::product_operations, {id});
        if (!operations.is_ok()) {
            throw std::runtime_error("Operations query failed");
        }
        product["operations"] = json::array();
        for (int i = 0; i < PQntuples(operations.get()); ++i) {
            product["operations"].push_back(OperationJson(operations.get(), i));
        }
        response =
            JsonResponse(200, product, ResponseContract::ProductWithOperations);
    });
    return response;
}

HttpResponse HandleCreateProduct(DbPool& db, const std::string& raw_body) {
    const auto body = validation::ParseBody(raw_body);
    if (!body) {
        return ErrorResponse(
            ApiError::ValidationError({{"body", "Некорректный JSON"}}));
    }
    const auto checked = validation::ValidateProductCreate(*body);
    if (!checked.ok()) {
        return ErrorResponse(ApiError::ValidationError(checked.errors));
    }
    const std::string name =
        validation::NormalizeName(body->at("name").get<std::string>());
    HttpResponse response;
    db.ExecTransaction([&](PGconn* conn) {
        inventory::LockProductNames(conn);
        auto existing = inventory::FindByName(conn, name);
        if (PQntuples(existing.get()) != 0) {
            response = ErrorResponse(ApiError::ValidationError(
                {{"name", "Товар с таким наименованием уже существует"}}));
            return;
        }
        auto result = inventory::CreateProduct(conn, name);
        response = JsonResponse(201, ProductJson(result.get(), 0, 0),
                                ResponseContract::Product);
    });
    return response;
}

HttpResponse HandleDeleteProduct(DbPool& db, int product_id) {
    const auto id = std::to_string(product_id);
    HttpResponse response;
    db.ExecTransaction([&](PGconn* conn) {
        auto lock = DbPool::ExecParamsTx(conn, sql_queries::product_lock, {id});
        if (!lock.is_ok()) {
            throw std::runtime_error("Lock failed");
        }
        if (PQntuples(lock.get()) == 0) {
            response = ErrorResponse(ApiError::NotFound("Товар не найден"));
            return;
        }
        auto stock =
            DbPool::ExecParamsTx(conn, sql_queries::product_stock, {id});
        if (!stock.is_ok() || PQntuples(stock.get()) != 1) {
            throw std::runtime_error("Stock failed");
        }
        if (std::string(PQgetvalue(stock.get(), 0, 0)) != "0") {
            response = ErrorResponse(ApiError::ValidationError(
                {{"stock", "Удаление возможно только при нулевом остатке"}}));
            return;
        }
        auto result =
            DbPool::ExecParamsTx(conn, sql_queries::product_delete, {id});
        if (!result.is_command_ok() ||
            std::string(PQcmdTuples(result.get())) != "1") {
            throw std::runtime_error("Delete failed");
        }
        response = {204, "application/json; charset=utf-8", ""};
    });
    return response;
}

HttpResponse HandleGetStatuses() {
    return JsonResponse(200, {{"statuses", json::array({1, 2, 3})}},
                        ResponseContract::Statuses);
}

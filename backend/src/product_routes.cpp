#include "sql_queries.hpp"
#include "../include/product_routes.h"

#include <nlohmann/json.hpp>

#include "../include/errors.h"
#include "../include/validation.h"
#include "operation_json.h"

using json = nlohmann::json;

namespace {
HttpResponse from_error(const ApiError& e) {
    return {e.http_status, "application/json; charset=utf-8",
            e.to_json().dump()};
}
}  // namespace

// GET /api/products?search=
HttpResponse handle_list_products(DbPool& db, const std::string& search,
                                  const std::string& sort) {
    if (!sort.empty() && sort != "name" && sort != "stock") {
        return from_error(ApiError::validation_error({{"sort", "Допустимые значения: name, stock"}}));
    }
    auto res = db.execParams(sql_queries::products_list, {search, sort});
    if (!res.is_ok()) {
        return from_error(ApiError::internal("DB error"));
    }

    json arr = json::array();
    for (int i = 0; i < PQntuples(res.get()); ++i) {
        arr.push_back(
            {{"id", std::stoi(PQgetvalue(res.get(), i, 0))},
             {"name", PQgetvalue(res.get(), i, 1)},
             {"status", db_mapping::statusFromDb(PQgetvalue(res.get(), i, 2))},
             {"createdAt", PQgetvalue(res.get(), i, 3)},
             {"stock", std::stoll(PQgetvalue(res.get(), i, 4))}, {"remains", std::stoll(PQgetvalue(res.get(), i, 4))}, {"actions", ""}, {"statusId", db_mapping::statusId(PQgetvalue(res.get(), i, 2))}});
    }
    return {200, "application/json; charset=utf-8", arr.dump()};
}

// GET /api/products/{id}
HttpResponse handle_get_product(DbPool& db, int product_id) {
    HttpResponse response;
    db.execTransaction([&](PGconn* conn) {
        auto snapshot = DbPool::execParamsTx(
            conn, sql_queries::snapshot, {});
        if (!snapshot.is_command_ok()) {
            throw std::runtime_error("snapshot failed");
        }
        response = [&]() -> HttpResponse {
            auto res = DbPool::execParamsTx(conn, sql_queries::product_get, {std::to_string(product_id)});
            if (!res.is_ok()) {
                return from_error(ApiError::internal("DB error"));
            }
            if (PQntuples(res.get()) == 0) {
                return from_error(ApiError::not_found("Товар не найден"));
            }

            json product = {{"id", std::stoi(PQgetvalue(res.get(), 0, 0))},
                            {"name", PQgetvalue(res.get(), 0, 1)},
                            {"status", db_mapping::statusFromDb(
                                           PQgetvalue(res.get(), 0, 2))},
                            {"createdAt", PQgetvalue(res.get(), 0, 3)},
                            {"stock", std::stoll(PQgetvalue(res.get(), 0, 4))}, {"remains", std::stoll(PQgetvalue(res.get(), 0, 4))}, {"actions", ""}, {"statusId", db_mapping::statusId(PQgetvalue(res.get(), 0, 2))}};

            std::string opsSql =
                sql_queries::product_operations;

            auto ops = DbPool::execParamsTx(conn, opsSql,
                                            {std::to_string(product_id)});
            if (!ops.is_ok()) {
                return from_error(ApiError::internal("DB error"));
            }

            product["operations"] = json::array();
            for (int i = 0; i < PQntuples(ops.get()); ++i) {
                product["operations"].push_back(operationJson(ops.get(), i));
            }

            return {200, "application/json; charset=utf-8", product.dump()};
        }();
    });
    return response;
}

// POST /api/products
HttpResponse handle_create_product(DbPool& db, const std::string& raw_body) {
    auto body = nlohmann::json::parse(raw_body, nullptr, false);
    if (body.is_discarded()) {
        return from_error(
            ApiError::validation_error({{"body", "invalid JSON"}}));
    }

    auto v = validation::validateProductCreate(body);
    if (!v.ok()) {
        return from_error(ApiError::validation_error(v.errors));
    }
    const std::string name =
        validation::normalizeName(body["name"].get<std::string>());
    auto res = db.execParams(
        sql_queries::product_create,
        {name, db_mapping::statusToDb("на складе")});
    if (!res.is_ok()) {
        return from_error(ApiError::internal("DB insert error"));
    }

    json product = {
        {"id", std::stoi(PQgetvalue(res.get(), 0, 0))},
        {"name", PQgetvalue(res.get(), 0, 1)},
        {"status", db_mapping::statusFromDb(PQgetvalue(res.get(), 0, 2))},
        {"createdAt", PQgetvalue(res.get(), 0, 3)},
        {"stock", 0}, {"remains", 0}, {"actions", ""}, {"statusId", db_mapping::statusId(PQgetvalue(res.get(), 0, 2))}};
    return {201, "application/json; charset=utf-8", product.dump()};
}

// DELETE /api/products/{id}
HttpResponse handle_delete_product(DbPool& db, int product_id) {
    auto res = db.execParams(sql_queries::product_delete,
                             {std::to_string(product_id)});
    if (!res.is_command_ok()) {
        return from_error(ApiError::internal("DB error"));
    }

    std::string affected = PQcmdTuples(res.get());
    if (affected == "0" || affected.empty()) {
        return from_error(ApiError::not_found("Товар не найден"));
    }

    return {204, "application/json; charset=utf-8", ""};
}

// GET /api/statuses
HttpResponse handle_get_statuses() {
    json arr = json::array();
    for (const auto& s : validation::storageStatuses()) {
        arr.push_back(s);
    }
    return {200, "application/json; charset=utf-8",
            json{{"statuses", arr}}.dump()};
}
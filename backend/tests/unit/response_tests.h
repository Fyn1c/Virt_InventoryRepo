#pragma once

#include "test_support.h"
#include "validation.h"

inline void TestResponses() {
    using nlohmann::json;
    using validation::ResponseContract;
    using validation::ValidateResponse;
    const json product = {{"id", 1},
                          {"name", "Chair"},
                          {"status", 1},
                          {"statusId", 1},
                          {"stock", 7},
                          {"remains", 7},
                          {"createdAt", "2026-12-08T10:00:00Z"},
                          {"actions", ""}};
    CHECK(ValidateResponse(product, ResponseContract::Product).ok());
    CHECK(
        ValidateResponse(json::array({product}), ResponseContract::ProductList)
            .ok());
    CHECK(ValidateResponse(json::array(), ResponseContract::ProductList).ok());
    for (const char* field : {"id", "name", "status", "statusId", "stock",
                              "remains", "createdAt", "actions"}) {
        auto bad = product;
        bad.erase(field);
        CHECK(!ValidateResponse(bad, ResponseContract::Product).ok());
    }
    for (const auto& status :
         {json("на складе"), json(0), json(4), json(1.0), json(true)}) {
        auto bad = product;
        bad["status"] = status;
        CHECK(!ValidateResponse(bad, ResponseContract::Product).ok());
    }
    auto bad = product;
    bad["remains"] = 8;
    CHECK(!ValidateResponse(bad, ResponseContract::Product).ok());
    bad = product;
    bad["stock"] = -1;
    CHECK(!ValidateResponse(bad, ResponseContract::Product).ok());
    bad = product;
    bad["createdAt"] = "2026-02-29T10:00:00Z";
    CHECK(!ValidateResponse(bad, ResponseContract::Product).ok());
    bad = product;
    bad["extra"] = 1;
    CHECK(!ValidateResponse(bad, ResponseContract::Product).ok());
    json operation = {{"id", 2},
                      {"productId", 1},
                      {"productName", "Chair"},
                      {"name", "Chair"},
                      {"type", "moving"},
                      {"quantity", 2},
                      {"createdAt", "2026-12-08T10:00:00.123456Z"},
                      {"date", "2026-12-08T10:00:00.123456Z"},
                      {"status", 3},
                      {"statusId", 3},
                      {"resultStatus", 3},
                      {"toStatus", 3},
                      {"targetStatus", 3},
                      {"previousStatus", 1},
                      {"fromStatus", 1}};
    CHECK(ValidateResponse(operation, ResponseContract::Operation).ok());
    bad = operation;
    bad["targetStatus"] = 2;
    CHECK(!ValidateResponse(bad, ResponseContract::Operation).ok());
    bad = operation;
    bad["fromStatus"] = nullptr;
    CHECK(!ValidateResponse(bad, ResponseContract::Operation).ok());
    operation["quantity"] = nullptr;
    CHECK(ValidateResponse(operation, ResponseContract::Operation).ok());
    bad = operation;
    bad["type"] = "income";
    CHECK(!ValidateResponse(bad, ResponseContract::Operation).ok());
    auto expense = operation;
    expense["type"] = "write_down";
    expense["quantity"] = 2;
    for (const auto& status : {json(1), json(2), json(nullptr)}) {
        for (const char* key : {"status", "statusId", "resultStatus",
                                "toStatus", "targetStatus"}) {
            expense[key] = status;
        }
        CHECK(ValidateResponse(expense, ResponseContract::Operation).ok());
    }
    for (const char* key :
         {"status", "statusId", "resultStatus", "toStatus", "targetStatus"}) {
        expense[key] = 3;
    }
    CHECK(!ValidateResponse(expense, ResponseContract::Operation).ok());
    for (const char* key :
         {"status", "statusId", "resultStatus", "toStatus", "targetStatus"}) {
        expense[key] = 2;
    }
    expense["fromStatus"] = nullptr;
    expense["previousStatus"] = nullptr;
    CHECK(!ValidateResponse(expense, ResponseContract::Operation).ok());
    auto detail = product;
    detail["operations"] = json::array({operation});
    CHECK(
        ValidateResponse(detail, ResponseContract::ProductWithOperations).ok());
    detail["operations"][0]["productId"] = 2;
    CHECK(!ValidateResponse(detail, ResponseContract::ProductWithOperations)
               .ok());
    CHECK(
        ValidateResponse(json::array(), ResponseContract::OperationList).ok());
    CHECK(ValidateResponse({{"statuses", json::array({1, 2, 3})}},
                           ResponseContract::Statuses)
              .ok());
    CHECK(!ValidateResponse({{"statuses", json::array({1.0, 2, 3})}},
                            ResponseContract::Statuses)
               .ok());
    CHECK(!ValidateResponse({{"statuses", json::array({1, 1, 3})}},
                            ResponseContract::Statuses)
               .ok());
    CHECK(ValidateResponse({{"code", "internal_error"},
                            {"message", "Internal server error"}},
                           ResponseContract::Error)
              .ok());
    CHECK(
        !ValidateResponse({{"code", "internal_error"}}, ResponseContract::Error)
             .ok());
    bool threw = false;
    try {
        validation::CheckedDump(bad, ResponseContract::Product);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);
}

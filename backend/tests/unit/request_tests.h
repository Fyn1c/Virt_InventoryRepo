#pragma once

#include "test_support.h"
#include "validation.h"

inline void TestRequests() {
    using nlohmann::json;
    using validation::kMaxBodyBytes;
    using validation::NormalizeName;
    using validation::ParseBody;
    using validation::ValidateOperationCreate;
    using validation::ValidateProductCreate;
    CHECK(ValidateProductCreate({{"name", " Chair "}}).ok());
    CHECK(NormalizeName(" Chair ") == "Chair");
    for (const auto& value : {json(nullptr), json(1), json(true), json::array(),
                              json(""), json(" "), json("\u00a0"), json("a\nb"),
                              json(std::string("a\0b", 3)), json("\xC0\xAF")}) {
        CHECK(!ValidateProductCreate({{"name", value}}).ok());
    }
    CHECK(!ValidateProductCreate(json::object()).ok());
    CHECK(!ValidateProductCreate({{"name", "Chair"}, {"stock", 7}}).ok());
    std::string name;
    for (int i = 0; i < 200; ++i) {
        name += "я";
    }
    CHECK(ValidateProductCreate({{"name", name}}).ok());
    CHECK(!ValidateProductCreate({{"name", name + "я"}}).ok());
    for (const auto& quantity :
         {json(0), json(-1), json(1.0), json(1.5), json(100001), json(true),
          json("7"), json(nullptr), json(UINT64_MAX)}) {
        CHECK(!ValidateOperationCreate(
                   {{"type", "income"}, {"quantity", quantity}})
                   .result.ok());
    }
    for (int quantity : {1, 100000}) {
        CHECK(ValidateOperationCreate(
                  {{"type", "income"}, {"quantity", quantity}})
                  .result.ok());
    }
    for (const auto& status : {json(1), json(2), json(3), json("На складе"),
                               json("выдано"), json("В резерве")}) {
        const auto checked = ValidateOperationCreate(
            {{"type", "moving"}, {"targetStatus", status}});
        CHECK(checked.result.ok());
        CHECK(checked.request.quantity == 0);
        CHECK(checked.request.target_status.has_value());
    }
    for (const auto& status : {json(0), json(4), json(1.0), json(true),
                               json("1"), json(nullptr), json(UINT64_MAX)}) {
        CHECK(!ValidateOperationCreate(
                   {{"type", "moving"}, {"targetStatus", status}})
                   .result.ok());
    }
    CHECK(!ValidateOperationCreate({{"type", "moving"}}).result.ok());
    CHECK(!ValidateOperationCreate({{"type", "income"}}).result.ok());
    CHECK(!ValidateOperationCreate(
               {{"type", "income"}, {"quantity", 1}, {"targetStatus", 2}})
               .result.ok());
    CHECK(!ValidateOperationCreate({{"type", "unknown"}, {"quantity", 1}})
               .result.ok());
    CHECK(!ValidateOperationCreate(
               {{"type", "income"}, {"quantity", 1}, {"createdAt", "fake"}})
               .result.ok());
    CHECK(ValidateOperationCreate(
              {{"type", "расход"}, {"quantity", 1}, {"targetStatus", nullptr}})
              .result.ok());
    CHECK(ParseBody(R"({"name":"Chair"})").has_value());
    CHECK(!ParseBody(R"({"name":"a","name":"b"})"));
    CHECK(!ParseBody(R"({"name":"a","\u006eame":"b"})"));
    CHECK(!ParseBody(R"({"x":[{"a":1,"a":2}]})"));
    CHECK(ParseBody(R"({"x":[{"a":1},{"a":2}]})").has_value());
    CHECK(!ParseBody("{"));
    CHECK(!ParseBody(std::string("{}\0x", 4)));
    CHECK(!ParseBody(std::string(1000, '[') + std::string(1000, ']')));
    CHECK(!ParseBody(std::string(kMaxBodyBytes + 1, ' ')));
}

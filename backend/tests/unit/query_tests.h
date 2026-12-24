#pragma once

#include "test_support.h"
#include "validation.h"

inline void TestQuery() {
    using validation::ParseId;
    using validation::ProductQuery;
    using validation::ValidateProductQuery;
    using validation::ValidateSearch;
    ProductQuery query;
    CHECK(ValidateProductQuery("", query).ok());
    CHECK(query.search.empty());
    CHECK(ValidateProductQuery("search=%D1%81%D1%82%D0%BE%D0%BB&sort=stock",
                               query)
              .ok());
    CHECK(query.search == "стол" && query.sort == "stock");
    CHECK(ValidateProductQuery("search=A+B%2B%26%3D%25", query).ok());
    CHECK(query.search == "A B+&=%");
    CHECK(ValidateProductQuery("search=%2527", query).ok());
    CHECK(query.search == "%27");
    CHECK(ValidateProductQuery("%73earch=chair", query).ok());
    CHECK(query.search == "chair");
    for (const char* raw :
         {"search=%", "search=%G0", "search=%FF", "search=%C0%AF",
          "search=%ED%A0%80", "search=%F4%90%80%80", "search=%00", "search=%0A",
          "search=%7F", "search=%C2%85", "search=a&search=b",
          "search=a&%73earch=b", "sort=unknown", "extra=x", "search=a&",
          "&search=a", "sort=name&sort=stock"}) {
        CHECK(!ValidateProductQuery(raw, query).ok());
    }
    CHECK(ValidateSearch(std::string(200, 'a'), "name").ok());
    CHECK(!ValidateSearch(std::string(201, 'a'), "name").ok());
    CHECK(!ValidateProductQuery(std::string(4097, 'a'), query).ok());
    CHECK(ValidateSearch("' OR 1=1 --", "").ok());
    CHECK(ParseId("1") == 1);
    CHECK(ParseId("2147483647") == 2147483647);
    for (const char* id : {"", "0", "-1", "+1", "1.0", "1e2", "1x",
                           "2147483648", "999999999999999999999"}) {
        CHECK(!ParseId(id));
    }
}

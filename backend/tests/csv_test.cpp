#include <iostream>
#include <random>
#include <string>

#include "csv_parser.h"
#include "unit/test_support.h"

namespace {

void TestValid() {
    auto result = csv::Parse(
        "\xEF\xBB\xBFname;quantity\r\nСтол;25\r\n"
        "\"Стул; белый \"\"А\"\"\";50\r\n");
    CHECK(result.ok());
    CHECK(result.rows.size() == 2);
    CHECK(result.rows[0].line == 2);
    CHECK(result.rows[0].name == "Стол");
    CHECK(result.rows[0].quantity == 25);
    CHECK(result.rows[1].name == "Стул; белый \"А\"");
    CHECK(result.rows[1].quantity == 50);
    result = csv::Parse("\"name\",\"quantity\"\n\"O'Reilly, 1\",\"100000\"");
    CHECK(result.ok());
    CHECK(result.rows[0].name == "O'Reilly, 1");
    CHECK(result.rows[0].quantity == 100000);
    result = csv::Parse("name;quantity\n" + std::string(800, 'a') + ";1");
    CHECK(result.ok());
}

void TestInvalid() {
    for (const std::string invalid : {"",
                                      "name;quantity",
                                      "quantity;name\nx;1",
                                      "name;quantity\nx;0",
                                      "name;quantity\nx;-1",
                                      "name;quantity\nx;+1",
                                      "name;quantity\nx;1.0",
                                      "name;quantity\nx;1e2",
                                      "name;quantity\nx;100001",
                                      "name;quantity\nx;2147483648",
                                      "name;quantity\nx; 1",
                                      "name;quantity\nx;",
                                      "name;quantity\nx;1;2",
                                      "name;quantity\nx,1",
                                      "name;quantity\nx;1\n\n",
                                      "name;quantity\n\"a\n b\";1",
                                      "name;quantity\n\"a\"b;1",
                                      "name;quantity\n\"a;1",
                                      "name;quantity\na\"b;1",
                                      "name;quantity\rX;1"}) {
        auto result = csv::Parse(invalid);
        CHECK(!result.ok());
        CHECK(result.rows.empty());
        CHECK(result.error_line >= 1);
    }
    std::string nul = "name;quantity\nx";
    nul += '\0';
    nul += ";1";
    CHECK(!csv::Parse(nul).ok());
    CHECK(!csv::Parse("name;quantity\nx;1\ny;0").ok());
    CHECK(csv::Parse("name;quantity\nx;1\ny;0").error_line == 3);
    CHECK(!csv::Parse("name;quantity\n" + std::string(801, 'a') + ";1").ok());
    CHECK(!csv::Parse(std::string(csv::kMaxBytes + 1, 'a')).ok());
}

void TestLimits() {
    std::string body = "name;quantity\n";
    for (std::size_t i = 0; i < csv::kMaxRows; ++i) {
        body += "x" + std::to_string(i) + ";1\n";
    }
    CHECK(csv::Parse(body).rows.size() == csv::kMaxRows);
    body += "overflow;1\n";
    const auto result = csv::Parse(body);
    CHECK(!result.ok());
    CHECK(result.error_line == 1002);
}

void TestMalformedInputs() {
    std::mt19937 rng(42);
    for (int i = 0; i < 10000; ++i) {
        std::string input = "name;quantity\n";
        int count = static_cast<int>(rng() % 300);
        while (count-- > 0) {
            input += static_cast<char>(rng() % 256);
        }
        const auto result = csv::Parse(input);
        if (result.ok()) {
            CHECK(!result.rows.empty());
            CHECK(result.rows.size() <= csv::kMaxRows);
            for (const auto& row : result.rows) {
                CHECK(row.quantity > 0 && row.quantity <= csv::kMaxQuantity);
            }
        } else {
            CHECK(result.rows.empty());
        }
    }
}

}  

int main() {
    try {
        TestValid();
        TestInvalid();
        TestLimits();
        TestMalformedInputs();
        std::cout << "CSV parser tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

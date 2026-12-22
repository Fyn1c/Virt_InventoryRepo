#include <iostream>

#include "request_budget.h"
#include "unit/query_tests.h"
#include "unit/request_tests.h"
#include "unit/response_tests.h"

void TestBudget() {
  RequestBudget budget(1);
  const auto start = std::chrono::steady_clock::now();
  CHECK(budget.Take(start));
  CHECK(budget.Take(start));
  CHECK(!budget.Take(start));
  CHECK(!budget.Take(start + std::chrono::milliseconds(500)));
  CHECK(budget.Take(start + std::chrono::seconds(1)));
  CHECK(!budget.Take(start + std::chrono::seconds(1)));
  CHECK(budget.Take(start + std::chrono::seconds(20)));
  CHECK(budget.Take(start + std::chrono::seconds(20)));
  CHECK(!budget.Take(start + std::chrono::seconds(20)));
}

void TestImportValidation() {
  using validation::ResponseContract;
  CHECK(validation::ValidateResponse(
      {{"imported", 3}, {"created", 1}, {"updated", 2}},
      ResponseContract::ImportResult).ok());
  CHECK(!validation::ValidateResponse(
      {{"imported", 3}, {"created", 0}, {"updated", 2}},
      ResponseContract::ImportResult).ok());
  CHECK(!validation::ValidateResponse(
      {{"imported", 1001}, {"created", 1001}, {"updated", 0}},
      ResponseContract::ImportResult).ok());
  CHECK(validation::IsSpreadsheetFormula("  =1+1"));
  CHECK(validation::IsSpreadsheetFormula("\u00A0@SUM(1)"));
  CHECK(validation::IsSpreadsheetFormula("\uFEFF\uFF1D1"));
  CHECK(!validation::IsSpreadsheetFormula("Стол 1+1"));
}

int main() {
  try {
    TestBudget();
    TestImportValidation();
    TestRequests();
    TestQuery();
    TestResponses();
    std::cout << "Request, query and response tests passed\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}

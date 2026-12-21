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

int main() {
  try {
    TestBudget();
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

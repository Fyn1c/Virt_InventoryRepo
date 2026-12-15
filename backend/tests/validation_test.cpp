#include <iostream>

#include "unit/query_tests.h"
#include "unit/request_tests.h"
#include "unit/response_tests.h"

int main() {
  try {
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

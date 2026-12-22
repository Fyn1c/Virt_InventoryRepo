#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace csv {

constexpr std::size_t kMaxBytes = 1024 * 1024;
constexpr std::size_t kMaxRows = 1000;
constexpr int kMaxQuantity = 100000;

struct Row {
  std::size_t line;
  std::string name;
  int quantity;
};

struct ParseResult {
  std::vector<Row> rows;
  std::size_t error_line = 0;
  std::string error;
  bool ok() const { return error.empty(); }
};

// UTF-8 CSV with a mandatory name,quantity header (semicolon or comma).
// Text validation (UTF-8, business name rules) is done by the API validator.
ParseResult Parse(const std::string& body);

}  // namespace csv

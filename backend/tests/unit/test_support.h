#pragma once

#include <stdexcept>
#include <string>

#include "validation.h"

inline void Check(bool condition, const char* expression, int line) {
  if (!condition) {
    throw std::runtime_error(std::string(expression) + " at line " +
                             std::to_string(line));
  }
}
#define CHECK(expression) Check((expression), #expression, __LINE__)

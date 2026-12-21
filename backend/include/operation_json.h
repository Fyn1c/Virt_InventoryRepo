#pragma once

#include <libpq-fe.h>

#include <nlohmann/json.hpp>
#include <string>

#include "db_mapping.h"

inline nlohmann::json ReadStatus(PGresult* result, int row, int column) {
    if (PQgetisnull(result, row, column)) {
        return nullptr;
    }
    return db_mapping::StatusId(PQgetvalue(result, row, column));
}

inline nlohmann::json OperationJson(PGresult* result, int row = 0) {
  using nlohmann::json;
  const auto to = ReadStatus(result, row, 5);
  const auto from = ReadStatus(result, row, 7);
  const std::string name = PQgetvalue(result, row, 2);
  const std::string date = PQgetvalue(result, row, 6);
  json quantity = nullptr;
  if (!PQgetisnull(result, row, 4)) {
    quantity = std::stoi(PQgetvalue(result, row, 4));
  }
  json operation = {
      {"id", std::stoll(PQgetvalue(result, row, 0))},
      {"productId", std::stoi(PQgetvalue(result, row, 1))},
      {"productName", name},
      {"name", name},
      {"type", db_mapping::TypeFromDb(PQgetvalue(result, row, 3))},
      {"quantity", quantity},
      {"createdAt", date},
      {"date", date},
      {"resultStatus", to},
      {"previousStatus", from},
      {"fromStatus", from},
      {"toStatus", to},
      {"targetStatus", to},
      {"status", to},
      {"statusId", to}};
  if (PQnfields(result) > 8 && !PQgetisnull(result, row, 8)) {
    operation["comment"] = PQgetvalue(result, row, 8);
  }
  return operation;

}

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "data_base_pool.h"

namespace inventory {

void LockProductNames(PGconn* conn);
PgResult FindByName(PGconn* conn, const std::string& name);
PgResult CreateProduct(PGconn* conn, const std::string& name);
std::int64_t ComputeStock(PGconn* conn, const std::string& id);
std::optional<std::string> IncomeStatus(const std::string& old_status,
                                        std::int64_t stock,
                                        std::int64_t quantity);

}

#pragma once
#include "db_mapping.h"
#include <libpq-fe.h>
#include <nlohmann/json.hpp>
inline nlohmann::json operationJson(PGresult* r, int i=0) {
    using nlohmann::json;
    auto status = [&](int col)->json { return PQgetisnull(r,i,col) ? json(nullptr) : json(db_mapping::statusFromDb(PQgetvalue(r,i,col))); };
    return {{"id",std::stoll(PQgetvalue(r,i,0))},{"productId",std::stoi(PQgetvalue(r,i,1))},
        {"productName",PQgetvalue(r,i,2)},{"type",db_mapping::typeFromDb(PQgetvalue(r,i,3))},
        {"quantity",PQgetisnull(r,i,4)?json(nullptr):json(std::stoi(PQgetvalue(r,i,4)))},
        {"resultStatus",status(5)},{"previousStatus",status(7)},{"fromStatus",status(7)},{"toStatus",status(5)}, {"createdAt",PQgetvalue(r,i,6)}};
}

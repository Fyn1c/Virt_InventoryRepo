#pragma once
#include "db_mapping.h"
#include <libpq-fe.h>
#include <nlohmann/json.hpp>

inline nlohmann::json operationJson(PGresult* r, int i = 0) {
	using nlohmann::json;
	auto status = [&](int col) -> json {
		return PQgetisnull(r, i, col) ? json(nullptr) : json(db_mapping::statusId(PQgetvalue(r, i, col)));
	};
	const auto to = status(5), from = status(7);
	return {{"id", std::stoll(PQgetvalue(r, i, 0))},
		{"productId", std::stoi(PQgetvalue(r, i, 1))},
		{"productName", PQgetvalue(r, i, 2)}, {"name", PQgetvalue(r, i, 2)},
		{"type", db_mapping::typeFromDb(PQgetvalue(r, i, 3))},
		{"quantity", PQgetisnull(r, i, 4) ? json(nullptr) : json(std::stoi(PQgetvalue(r, i, 4)))},
		{"createdAt", PQgetvalue(r, i, 6)}, {"date", PQgetvalue(r, i, 6)},
		{"resultStatus", to}, {"previousStatus", from}, {"fromStatus", from},
		{"toStatus", to}, {"targetStatus", to}, {"status", to}, {"statusId", to}};
}

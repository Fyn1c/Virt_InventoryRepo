#pragma once

#include <string>

#include "data_base_pool.h"

struct HttpResponse {
    int status_code = 200;
    std::string content_type = "application/json; charset=utf-8";
    std::string body;
};

HttpResponse HandleCreateOperation(DbPool& db, int product_id,
                                   const std::string& raw_body);
HttpResponse HandleListOperations(DbPool& db, const std::string& query,
                                  bool csv);

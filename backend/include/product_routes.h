#pragma once

#include <string>

#include "data_base_pool.h"
#include "operations_routes.hpp"

HttpResponse HandleListProducts(DbPool& db, const std::string& search,
                                const std::string& sort = "");
HttpResponse HandleGetProduct(DbPool& db, int product_id);
HttpResponse HandleCreateProduct(DbPool& db, const std::string& raw_body);
HttpResponse HandleDeleteProduct(DbPool& db, int product_id);
HttpResponse HandleGetStatuses();

#pragma once

#include <string>

#include "operations_routes.hpp"

HttpResponse HandleImportProducts(DbPool& db, const std::string& raw_body);

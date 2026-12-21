#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "operations_routes.hpp"
#include "validation.h"

struct ApiError {
    int http_status{};
    std::string code;
    std::string message;
    std::vector<validation::FieldError> fields;

    nlohmann::json ToJson() const;
    static ApiError ValidationError(
        const std::vector<validation::FieldError>& fields);
    static ApiError NotFound(const std::string& what);
    static ApiError InsufficientStock(const std::string& message);
    static ApiError Internal();
};

HttpResponse ErrorResponse(const ApiError& error);
HttpResponse JsonResponse(int status, const nlohmann::json& body,
                          validation::ResponseContract contract);

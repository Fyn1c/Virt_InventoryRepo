#include "errors.h"

nlohmann::json ApiError::ToJson() const {
    nlohmann::json body = {{"code", code}, {"message", message}};
    if (!fields.empty()) {
        body["fields"] = nlohmann::json::array();
        for (const auto& field : fields) {
            body["fields"].push_back(
                {{"field", field.field}, {"message", field.message}});
        }
    }
    return body;
}

ApiError ApiError::ValidationError(
    const std::vector<validation::FieldError>& fields) {
    return {400, "validation_error", "Ошибка валидации", fields};
}

ApiError ApiError::NotFound(const std::string& what) {
    return {404, "not_found", what, {}};
}

ApiError ApiError::InsufficientStock(const std::string& message) {
    return {400, "insufficient_stock", message, {{"quantity", message}}};
}

ApiError ApiError::Internal() {
    return {500, "internal_error", "Внутренняя ошибка сервера", {}};
}

HttpResponse JsonResponse(int status, const nlohmann::json& body,
                          validation::ResponseContract contract) {
    return {status, "application/json; charset=utf-8",
            validation::CheckedDump(body, contract)};
}

HttpResponse ErrorResponse(const ApiError& error) {
    return JsonResponse(error.http_status, error.ToJson(),
                        validation::ResponseContract::Error);
}
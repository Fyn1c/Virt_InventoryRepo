#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

#include "db_mapping.h"

namespace validation {

struct FieldError {
    std::string field;
    std::string message;
};

struct Result {
    std::vector<FieldError> errors;
    bool ok() const { return errors.empty(); }
    void Add(const std::string& field, const std::string& message);
};

constexpr std::size_t kMaxBodyBytes = 65536;
constexpr std::size_t kMaxTargetBytes = 4096;
constexpr std::int64_t kMaxStock = 100000;
constexpr std::int64_t kMaxSafeInteger = 9007199254740991LL;

enum class OperationType { Income, Expense, Move };
struct OperationRequest {
    OperationType type{};
    std::int64_t quantity{};
    std::optional<db_mapping::ProductStatus> target_status;
};
struct OperationValidation {
    Result result;
    OperationRequest request;
};
struct ProductQuery {
    std::string search;
    std::string sort;
};

enum class ResponseContract {
    Product,
    ProductWithOperations,
    ProductList,
    Operation,
    OperationList,
    Statuses,
    ImportResult,
    Error
};

std::optional<nlohmann::json> ParseBody(const std::string& raw);
std::string NormalizeName(const std::string& name);
bool IsSpreadsheetFormula(const std::string& text);
Result ValidateProductCreate(const nlohmann::json& body);
OperationValidation ValidateOperationCreate(const nlohmann::json& body);
Result ValidateProductQuery(const std::string& raw, ProductQuery& query);
Result ValidateSearch(const std::string& search, const std::string& sort);
std::optional<std::string> DecodeUrl(const std::string& raw, bool query);
std::optional<int> ParseId(const std::string& raw);
Result ValidateResponse(const nlohmann::json& body, ResponseContract contract);
std::string CheckedDump(const nlohmann::json& body, ResponseContract contract);

}

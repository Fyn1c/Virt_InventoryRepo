#pragma once

#include <nlohmann/json.hpp>
#include "db_mapping.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace validation {

std::string normalizeName(const std::string& name);

struct FieldError {
	std::string field;
	std::string message;
};

struct Result {
	std::vector<FieldError> errors;

	bool ok() const { return errors.empty(); }
	void add(const std::string& field, const std::string& message);
};

inline constexpr std::size_t kNameMaxLength = 200;
inline constexpr std::int64_t kQuantityMin  = 1;
inline constexpr std::int64_t kQuantityMax  = 100000;

enum class OperationType {
	Income,
	Expense,
	Move
};

const std::vector<int>& storageStatuses();
const std::vector<std::string>& operationTypes();

bool isStorageStatus(int s);
bool isOperationType(const std::string& s);

std::optional<OperationType> parseOperationType(const std::string& s);
std::string toString(OperationType t);
Result validateProductCreate(const nlohmann::json& body);

struct OperationRequest {
	OperationType              type{};
	std::int64_t               quantity{};
	std::optional<db_mapping::ProductStatus> targetStatus;
};

struct OperationValidation {
	Result           result;
	OperationRequest request;
};

OperationValidation validateOperationCreate(const nlohmann::json& body);

enum class ResponseContract { Product, ProductWithOperations, ProductList, Operation, OperationList, Statuses, Error };
Result validateResponse(const nlohmann::json& body, ResponseContract contract);
// Throws before an invalid response can be sent or a write transaction committed.
std::string checkedDump(const nlohmann::json& body, ResponseContract contract);
}
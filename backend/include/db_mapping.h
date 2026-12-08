#pragma once
#include <optional>
#include <stdexcept>
#include <string>

namespace db_mapping {
enum class ProductStatus : int { OnWarehouse = 1, Given = 2, Reserved = 3 };
inline std::optional<ProductStatus> parseStatusId(int id) {
	switch (id) {
		case 1: return ProductStatus::OnWarehouse;
		case 2: return ProductStatus::Given;
		case 3: return ProductStatus::Reserved;
		default: return std::nullopt;
	}
}
inline ProductStatus statusFromDb(const std::string& s) {
	if (s == "on warehouse") return ProductStatus::OnWarehouse;
	if (s == "given") return ProductStatus::Given;
	if (s == "reserved") return ProductStatus::Reserved;
	throw std::runtime_error("Unknown database status");
}
inline int statusId(const std::string& s) {
	return static_cast<int>(statusFromDb(s));
}
inline std::string statusToDb(ProductStatus s) {
	switch (s) {
		case ProductStatus::OnWarehouse: return "on warehouse";
		case ProductStatus::Given: return "given";
		case ProductStatus::Reserved: return "reserved";
	}
	throw std::runtime_error("Unknown status ID");
}
inline std::optional<ProductStatus> parseLegacyStatus(const std::string& s) {
	if (s == "на складе" || s == "На складе") return ProductStatus::OnWarehouse;
	if (s == "выдано" || s == "Выдано") return ProductStatus::Given;
	if (s == "в резерве" || s == "В резерве") return ProductStatus::Reserved;
	return std::nullopt;
}
inline std::string typeFromDb(const std::string& s) {
	if (s == "in") return "income";
	if (s == "out") return "write_down";
	if (s == "move") return "moving";
	throw std::runtime_error("Unknown database operation type");
}
}

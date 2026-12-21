#pragma once

#include <optional>
#include <stdexcept>
#include <string>

namespace db_mapping {

enum class ProductStatus : int { OnWarehouse = 1, Given = 2, Reserved = 3 };

inline std::optional<ProductStatus> ParseStatusId(int id) {
    switch (id) {
        case 1:
            return ProductStatus::OnWarehouse;
        case 2:
            return ProductStatus::Given;
        case 3:
            return ProductStatus::Reserved;
        default:
            return std::nullopt;
    }
}

inline ProductStatus StatusFromDb(const std::string& status) {
    if (status == "on warehouse") {
        return ProductStatus::OnWarehouse;
    }
    if (status == "given") {
        return ProductStatus::Given;
    }
    if (status == "reserved") {
        return ProductStatus::Reserved;
    }
    throw std::runtime_error("Unknown database status");
}

inline int StatusId(const std::string& status) {
    return static_cast<int>(StatusFromDb(status));
}

inline std::string StatusToDb(ProductStatus status) {
    switch (status) {
        case ProductStatus::OnWarehouse:
            return "on warehouse";
        case ProductStatus::Given:
            return "given";
        case ProductStatus::Reserved:
            return "reserved";
    }
    throw std::runtime_error("Unknown status ID");
}

inline std::optional<ProductStatus> ParseLegacyStatus(
    const std::string& status) {
    if (status == "на складе" || status == "На складе") {
        return ProductStatus::OnWarehouse;
    }
    if (status == "выдано" || status == "Выдано") {
        return ProductStatus::Given;
    }
    if (status == "в резерве" || status == "В резерве") {
        return ProductStatus::Reserved;
    }
    return std::nullopt;
}

inline std::string TypeFromDb(const std::string& type) {
    if (type == "in") {
        return "income";
    }
    if (type == "out") {
        return "write_down";
    }
    if (type == "move") {
        return "moving";
    }
    throw std::runtime_error("Unknown database operation type");
}

}  

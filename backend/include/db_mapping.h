#pragma once
#include <string>
namespace db_mapping {
inline constexpr const char* stock = "COALESCE(SUM(CASE WHEN o.type='in' THEN o.quantity WHEN o.type='out' THEN -o.quantity ELSE 0 END), 0)";
inline std::string statusToDb(const std::string& s) {
    if (s == "на складе") return "on warehouse";
    if (s == "выдано") return "given";
    if (s == "в резерве") return "reserved";
    return s;
}
inline std::string statusFromDb(const std::string& s) {
    if (s == "on warehouse") return "на складе";
    if (s == "given") return "выдано";
    if (s == "reserved") return "в резерве";
    return s;
}
inline std::string typeFromDb(const std::string& s) {
    if (s == "in") return "приход";
    if (s == "out") return "расход";
    if (s == "move") return "перемещение";
    return s;
}
}

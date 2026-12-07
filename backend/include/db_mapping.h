#pragma once
#include <string>
namespace db_mapping {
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
inline int statusId(const std::string& s) {
    if (s == "on warehouse") return 1;
    if (s == "given") return 2;
    if (s == "reserved") return 3;
    return 0;
}
inline std::string typeFromDb(const std::string& s) {
    if (s == "in") return "приход";
    if (s == "out") return "расход";
    if (s == "move") return "перемещение";
    return s;
}
}

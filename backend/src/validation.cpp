#include "validation.h"

#include <charconv>
#include <set>
#include <stdexcept>

#include "json_schemas.h"

namespace validation {
namespace {
using nlohmann::json;

bool InspectText(const std::string& text, std::size_t& length, bool& nonblank) {
    length = 0;
    nonblank = false;
    for (std::size_t i = 0; i < text.size();) {
        unsigned int cp = static_cast<unsigned char>(text[i++]);
        unsigned int minimum = 0;
        int extra = 0;
        if (cp >= 0xC2 && cp <= 0xDF) {
            cp &= 0x1F;
            extra = 1;
            minimum = 0x80;
        } else if (cp >= 0xE0 && cp <= 0xEF) {
            cp &= 0x0F;
            extra = 2;
            minimum = 0x800;
        } else if (cp >= 0xF0 && cp <= 0xF4) {
            cp &= 0x07;
            extra = 3;
            minimum = 0x10000;
        } else if (cp >= 0x80) {
            return false;
        }
        for (int j = 0; j < extra; ++j) {
            if (i == text.size()) {
                return false;
            }
            unsigned int byte = static_cast<unsigned char>(text[i++]);
            if ((byte & 0xC0) != 0x80) {
                return false;
            }
            cp = (cp << 6) | (byte & 0x3F);
        }
        if (cp < minimum || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF) ||
            cp < 0x20 || (cp >= 0x7F && cp <= 0x9F)) {
            return false;
        }
        ++length;
        const bool space = cp == 0x20 || cp == 0xA0 || cp == 0x1680 ||
                           (cp >= 0x2000 && cp <= 0x200A) || cp == 0x2028 ||
                           cp == 0x2029 || cp == 0x202F || cp == 0x205F ||
                           cp == 0x3000;
        if (!space) {
            nonblank = true;
        }
    }
    return true;
}

const json& Schemas() {
    static const json schemas = json::parse(kJsonSchemas);
    return schemas;
}

bool MatchesType(const json& value, const json& type) {
    if (type.is_array()) {
        for (const auto& option : type) {
            if (MatchesType(value, option)) {
                return true;
            }
        }
        return false;
    }
    if (type == "object") {
        return value.is_object();
    }
    if (type == "array") {
        return value.is_array();
    }
    if (type == "string") {
        return value.is_string();
    }
    if (type == "integer") {
        return value.is_number_integer();
    }
    if (type == "null") {
        return value.is_null();
    }
    throw std::logic_error("Unsupported schema type");
}

std::string Child(const std::string& path, const std::string& key) {
    return path == "body" ? key : path + "." + key;
}

void CheckSchema(const json& value, const json& schema, const std::string& path,
                 Result& result) {
    if (!result.ok()) {
        return;
    }
    static const std::set<std::string> supported = {
        "$ref",      "type",
        "enum",      "minimum",
        "maximum",   "minLength",
        "maxLength", "properties",
        "required",  "additionalProperties",
        "items"};
    for (auto it = schema.begin(); it != schema.end(); ++it) {
        if (supported.count(it.key()) == 0) {
            throw std::logic_error("Unsupported schema keyword");
        }
    }
    if (schema.contains("$ref")) {
        const auto ref = schema.at("$ref").get<std::string>();
        const std::string prefix = "#/definitions/";
        if (ref.compare(0, prefix.size(), prefix) != 0 || schema.size() != 1) {
            throw std::logic_error("Unsupported schema reference");
        }
        CheckSchema(value,
                    Schemas().at("definitions").at(ref.substr(prefix.size())),
                    path, result);
        return;
    }
    if (schema.contains("type") && !MatchesType(value, schema.at("type"))) {
        result.Add(path, "Некорректный тип данных");
        return;
    }
    if (schema.contains("enum")) {
        bool found = false;
        for (const auto& option : schema.at("enum")) {
            if (value == option) {
                found = true;
            }
        }
        if (!found) {
            result.Add(path, "Недопустимое значение");
        }
    }
    if (value.is_number_integer()) {
        if (value.is_number_unsigned()) {
            const auto number = value.get<std::uint64_t>();
            if ((schema.contains("minimum") &&
                 number < schema.at("minimum").get<std::uint64_t>()) ||
                (schema.contains("maximum") &&
                 number > schema.at("maximum").get<std::uint64_t>())) {
                result.Add(path, "Число вне допустимого диапазона");
            }
        } else {
            const auto number = value.get<std::int64_t>();
            if ((schema.contains("minimum") &&
                 number < schema.at("minimum").get<std::int64_t>()) ||
                (schema.contains("maximum") &&
                 number > schema.at("maximum").get<std::int64_t>())) {
                result.Add(path, "Число вне допустимого диапазона");
            }
        }
    }
    if (value.is_string()) {
        std::size_t length;
        bool nonblank;
        if (!InspectText(value.get_ref<const std::string&>(), length,
                         nonblank)) {
            result.Add(path, "Недопустимые символы или кодировка UTF-8");
        } else if ((schema.contains("minLength") &&
                    length < schema.at("minLength").get<std::size_t>()) ||
                   (schema.contains("maxLength") &&
                    length > schema.at("maxLength").get<std::size_t>())) {
            result.Add(path, "Недопустимая длина строки");
        }
    }
    if (value.is_object() && schema.contains("properties")) {
        const auto& properties = schema.at("properties");
        if (schema.contains("required")) {
            for (const auto& key : schema.at("required")) {
                const auto name = key.get<std::string>();
                if (!value.contains(name)) {
                    result.Add(Child(path, name), "Обязательное поле");
                }
            }
        }
        for (auto it = value.begin(); it != value.end() && result.ok(); ++it) {
            if (properties.contains(it.key())) {
                CheckSchema(it.value(), properties.at(it.key()),
                            Child(path, it.key()), result);
            } else if (schema.value("additionalProperties", true) == false) {
                result.Add(path, "Неизвестное поле");
            }
        }
    }
    if (value.is_array() && schema.contains("items")) {
        for (std::size_t i = 0; i < value.size() && result.ok(); ++i) {
            CheckSchema(value[i], schema.at("items"),
                        path + "." + std::to_string(i), result);
        }
    }
}

Result ValidateSchema(const json& value, const char* name) {
    Result result;
    CheckSchema(value, Schemas().at("definitions").at(name), "body", result);
    return result;
}

bool Nonblank(const std::string& text) {
    std::size_t length;
    bool nonblank;
    return InspectText(text, length, nonblank) && nonblank;
}

bool Timestamp(const std::string& s) {
    if (s.size() != 20 && s.size() != 27) {
        return false;
    }
    if (s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':' ||
        s[16] != ':' || s.back() != 'Z') {
        return false;
    }
    for (std::size_t i = 0; i + 1 < s.size(); ++i) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16) {
            continue;
        }
        if (i == 19 && s.size() == 27) {
            if (s[i] != '.') {
                return false;
            }
            continue;
        }
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
    }
    const int year = std::stoi(s.substr(0, 4));
    const int month = std::stoi(s.substr(5, 2));
    const int day = std::stoi(s.substr(8, 2));
    if (year < 1 || month < 1 || month > 12) {
        return false;
    }
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return day >= 1 && day <= days[month - 1] + (month == 2 && leap) &&
           std::stoi(s.substr(11, 2)) <= 23 &&
           std::stoi(s.substr(14, 2)) <= 59 && std::stoi(s.substr(17, 2)) <= 59;
}

void Require(Result& result, bool condition, const std::string& field) {
    if (!condition) {
        result.Add(field, "Несогласованные данные");
    }
}

void CheckOperation(const json& op, Result& result) {
    Require(result, Nonblank(op.at("name").get<std::string>()), "name");
    Require(result, op.at("name") == op.at("productName"), "productName");
    Require(result, Timestamp(op.at("createdAt").get<std::string>()),
            "createdAt");
    Require(result, op.at("createdAt") == op.at("date"), "date");
    for (const char* key :
         {"statusId", "resultStatus", "toStatus", "targetStatus"}) {
        Require(result, op.at("status") == op.at(key), key);
    }
    Require(result, op.at("previousStatus") == op.at("fromStatus"),
            "fromStatus");
    if (op.at("type") == "moving") {
        Require(result, !op.at("status").is_null(), "status");
        Require(result, !op.at("fromStatus").is_null(), "fromStatus");
    } else {
        Require(result, !op.at("quantity").is_null(), "quantity");
        if (op.at("type") == "income") {
            Require(result, op.at("fromStatus").is_null(), "fromStatus");
        } else {
            const auto& status = op.at("status");
            Require(result, status.is_null() || status == 1 || status == 2,
                    "status");
            if (!status.is_null()) {
                Require(result, !op.at("fromStatus").is_null(), "fromStatus");
            }
        }
    }
}

void CheckProduct(const json& product, Result& result) {
    Require(result, Nonblank(product.at("name").get<std::string>()), "name");
    Require(result, Timestamp(product.at("createdAt").get<std::string>()),
            "createdAt");
    Require(result, product.at("status") == product.at("statusId"), "statusId");
    Require(result, product.at("stock") == product.at("remains"), "remains");
    if (product.contains("operations")) {
        for (const auto& op : product.at("operations")) {
            if (!result.ok()) {
                break;
            }
            CheckOperation(op, result);
            Require(result, op.at("productId") == product.at("id"),
                    "operations.productId");
            Require(result, op.at("productName") == product.at("name"),
                    "operations.productName");
        }
    }
}

int Hex(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

}  

void Result::Add(const std::string& field, const std::string& message) {
    if (errors.size() < 16) {
        errors.push_back({field, message});
    }
}

std::optional<json> ParseBody(const std::string& raw) {
    if (raw.empty() || raw.size() > kMaxBodyBytes ||
        raw.find('\0') != std::string::npos) {
        return std::nullopt;
    }
    struct InvalidBody {};
    std::vector<std::set<std::string>> keys;
    try {
        auto callback = [&](int depth, json::parse_event_t event, json& value) {
            if (depth > 16) {
                throw InvalidBody{};
            }
            if (event == json::parse_event_t::object_start) {
                keys.emplace_back();
            }
            if (event == json::parse_event_t::key) {
                if (keys.empty() ||
                    !keys.back().insert(value.get<std::string>()).second) {
                    throw InvalidBody{};
                }
            }
            if (event == json::parse_event_t::object_end) {
                if (keys.empty()) {
                    throw InvalidBody{};
                }
                keys.pop_back();
            }
            return true;
        };
        return json::parse(raw, callback);
    } catch (const InvalidBody&) {
        return std::nullopt;
    } catch (const json::exception&) {
        return std::nullopt;
    }
}

std::string NormalizeName(const std::string& name) {
    const auto first = name.find_first_not_of(' ');
    if (first == std::string::npos) {
        return "";
    }
    return name.substr(first, name.find_last_not_of(' ') - first + 1);
}
bool IsSpreadsheetFormula(const std::string& text) {
    std::size_t pos = 0;
    while (pos < text.size()) {
        const auto byte = static_cast<unsigned char>(text[pos]);
        if (byte <= 0x20 || byte == 0x7F) {
            ++pos;
            continue;
        }
        bool skipped = false;
        for (const std::string prefix :
             {"\u00A0", "\u1680", "\u2000", "\u2001", "\u2002", "\u2003",
              "\u2004", "\u2005", "\u2006", "\u2007", "\u2008", "\u2009",
              "\u200A", "\u200B", "\u200C", "\u200D", "\u200E", "\u200F",
              "\u2028", "\u2029", "\u202A", "\u202B", "\u202C", "\u202D",
              "\u202E", "\u202F", "\u205F", "\u2060", "\u2066", "\u2067",
              "\u2068", "\u2069", "\u3000", "\uFEFF"}) {
            if (text.compare(pos, prefix.size(), prefix) == 0) {
                pos += prefix.size();
                skipped = true;
                break;
            }
        }
        if (!skipped) {
            break;
        }
    }
    if (pos == text.size()) {
        return false;
    }
    if (std::string("=+-@").find(text[pos]) != std::string::npos) {
        return true;
    }
    for (const std::string prefix : {"\uFF1D", "\uFF0B", "\uFF0D", "\uFF20"}) {
        if (text.compare(pos, prefix.size(), prefix) == 0) {
            return true;
        }
    }
    return false;
}

Result ValidateProductCreate(const json& body) {
    auto result = ValidateSchema(body, "productCreate");
    if (result.ok() && !Nonblank(body.at("name").get<std::string>())) {
        result.Add("name", "Наименование не может быть пустым");
    }
    return result;
}

OperationValidation ValidateOperationCreate(const json& body) {
    OperationValidation out;
    out.result = ValidateSchema(body, "operationCreate");
    if (!out.result.ok()) {
        return out;
    }
    if (body.contains("comment") &&
        !Nonblank(body.at("comment").get<std::string>())) {
        out.result.Add("comment", "Введите текст комментария");
    }
    const auto& type = body.at("type");
    if (type == "income" || type == "приход") {
        out.request.type = OperationType::Income;
    } else if (type == "write_down" || type == "расход") {
        out.request.type = OperationType::Expense;
    } else {
        out.request.type = OperationType::Move;
    }
    const bool move = out.request.type == OperationType::Move;
    if (body.contains("quantity")) {
        out.request.quantity = body.at("quantity").get<std::int64_t>();
    } else if (!move) {
        out.result.Add("quantity", "Количество обязательно");
    }
    if (!move && out.request.quantity > kMaxStock) {
        out.result.Add("quantity", "Допустимое количество от 1 до 100000");
    }
    if (move) {
        if (!body.contains("targetStatus") ||
            body.at("targetStatus").is_null()) {
            out.result.Add("targetStatus", "Укажите новый статус");
        } else {
            const auto& value = body.at("targetStatus");
            if (value.is_string()) {
                out.request.target_status =
                    db_mapping::ParseLegacyStatus(value.get<std::string>());
            } else {
                out.request.target_status =
                    db_mapping::ParseStatusId(value.get<int>());
            }
            if (!out.request.target_status) {
                out.result.Add("targetStatus", "Недопустимый статус");
            }
        }
    } else if (body.contains("targetStatus") &&
               !body.at("targetStatus").is_null()) {
        out.result.Add("targetStatus",
                       "Статус допустим только при перемещении");
    }
    return out;
}

std::optional<std::string> DecodeUrl(const std::string& raw, bool query) {
    if (raw.size() > kMaxTargetBytes) {
        return std::nullopt;
    }
    std::string decoded;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        char c = raw[i];
        if (c == '%') {
            if (i + 2 >= raw.size()) {
                return std::nullopt;
            }
            const int a = Hex(raw[i + 1]);
            const int b = Hex(raw[i + 2]);
            if (a < 0 || b < 0) {
                return std::nullopt;
            }
            c = static_cast<char>(a * 16 + b);
            i += 2;
        } else if (query && c == '+') {
            c = ' ';
        }
        decoded += c;
    }
    std::size_t length;
    bool nonblank;
    if (!InspectText(decoded, length, nonblank)) {
        return std::nullopt;
    }
    return decoded;
}

std::optional<int> ParseId(const std::string& raw) {
    if (raw.empty() || raw.size() > 10) {
        return std::nullopt;
    }
    int id = 0;
    const auto parsed =
        std::from_chars(raw.data(), raw.data() + raw.size(), id);
    if (parsed.ec != std::errc{} || parsed.ptr != raw.data() + raw.size() ||
        id <= 0) {
        return std::nullopt;
    }
    return id;
}

Result ValidateSearch(const std::string& search, const std::string& sort) {
    return ValidateSchema(json{{"search", search}, {"sort", sort}},
                          "productQuery");
}

Result ValidateProductQuery(const std::string& raw, ProductQuery& query) {
    Result result;
    query = {};
    if (raw.size() > kMaxTargetBytes) {
        result.Add("query", "Слишком длинный запрос");
        return result;
    }
    json values = json::object();
    std::size_t pos = 0;
    while (pos < raw.size()) {
        const auto end = raw.find('&', pos);
        const auto item =
            raw.substr(pos, end == std::string::npos ? end : end - pos);
        const auto eq = item.find('=');
        const auto key = DecodeUrl(item.substr(0, eq), true);
        const auto value =
            DecodeUrl(eq == std::string::npos ? "" : item.substr(eq + 1), true);
        if (!key || !value || (*key != "search" && *key != "sort") ||
            values.contains(*key)) {
            result.Add("query",
                       "Некорректный, неизвестный или повторный параметр");
            return result;
        }
        values[*key] = *value;
        if (end == std::string::npos) {
            break;
        }
        pos = end + 1;
        if (pos == raw.size()) {
            result.Add("query", "Пустой параметр");
            return result;
        }
    }
    result = ValidateSchema(values, "productQuery");
    if (result.ok()) {
        query.search = values.value("search", std::string{});
        query.sort = values.value("sort", std::string{});
    }
    return result;
}

Result ValidateResponse(const json& body, ResponseContract contract) {
    const char* name = nullptr;
    switch (contract) {
        case ResponseContract::Product:
            name = "product";
            break;
        case ResponseContract::ProductWithOperations:
            name = "productWithOperations";
            break;
        case ResponseContract::ProductList:
            name = "productList";
            break;
        case ResponseContract::Operation:
            name = "operation";
            break;
        case ResponseContract::OperationList:
            name = "operationList";
            break;
        case ResponseContract::Statuses:
            name = "statuses";
            break;
        case ResponseContract::ImportResult:
            name = "importResult";
            break;
        case ResponseContract::Error:
            name = "error";
            break;
    }
    if (!name) {
        throw std::logic_error("Unknown response contract");
    }
    auto result = ValidateSchema(body, name);
    if (!result.ok()) {
        return result;
    }
    switch (contract) {
        case ResponseContract::Product:
        case ResponseContract::ProductWithOperations:
            CheckProduct(body, result);
            break;
        case ResponseContract::Operation:
            CheckOperation(body, result);
            break;
        case ResponseContract::ProductList:
        case ResponseContract::OperationList:
            for (const auto& item : body) {
                if (!result.ok()) {
                    break;
                }
                if (contract == ResponseContract::ProductList) {
                    CheckProduct(item, result);
                } else {
                    CheckOperation(item, result);
                }
            }
            break;
        case ResponseContract::Statuses:
            break;
        case ResponseContract::ImportResult:
            Require(result,
                    body.at("imported").get<int>() ==
                        body.at("created").get<int>() +
                            body.at("updated").get<int>(),
                    "imported");
            break;
        case ResponseContract::Error:
            Require(result, Nonblank(body.at("message").get<std::string>()),
                    "message");
            if (body.contains("fields")) {
                for (const auto& field : body.at("fields")) {
                    Require(
                        result,
                        Nonblank(field.at("field").get<std::string>()) &&
                            Nonblank(field.at("message").get<std::string>()),
                        "fields");
                }
            }
            break;
    }
    return result;
}

std::string CheckedDump(const json& body, ResponseContract contract) {
    if (!ValidateResponse(body, contract).ok()) {
        throw std::runtime_error("Invalid API response");
    }
    return body.dump();
}

}  
#include "csv_parser.h"

#include <charconv>
#include <utility>
#include <vector>

namespace csv {
namespace {

constexpr std::size_t kMaxCellBytes = 800;

ParseResult Error(std::size_t line, const std::string& message) {
    return {{}, line, message};
}

bool ReadRecord(const std::string& body, std::size_t& pos, char delimiter,
                std::vector<std::string>& fields) {
    fields.clear();
    while (true) {
        if (fields.size() == 2) {
            return false;
        }
        std::string cell;
        const bool quoted = pos < body.size() && body[pos] == '"';
        if (quoted) {
            ++pos;
            bool closed = false;
            while (pos < body.size()) {
                char c = body[pos++];
                if (c == '"') {
                    if (pos < body.size() && body[pos] == '"') {
                        ++pos;
                    } else {
                        closed = true;
                        break;
                    }
                } else if (c == '\r' || c == '\n' || c == '\0') {
                    return false;
                }
                cell += c;
                if (cell.size() > kMaxCellBytes) {
                    return false;
                }
            }
            if (!closed) {
                return false;
            }
        } else {
            while (pos < body.size() && body[pos] != delimiter &&
                   body[pos] != '\r' && body[pos] != '\n') {
                char c = body[pos++];
                if (c == '"' || c == '\0') {
                    return false;
                }
                cell += c;
                if (cell.size() > kMaxCellBytes) {
                    return false;
                }
            }
        }
        fields.push_back(std::move(cell));
        if (pos == body.size()) {
            return fields.size() == 2;
        }
        const char next = body[pos++];
        if (next == delimiter) {
            continue;
        }
        if (next == '\r') {
            if (pos == body.size() || body[pos++] != '\n') {
                return false;
            }
        } else if (next != '\n') {
            return false;
        }
        return fields.size() == 2;
    }
}

bool ReadHeader(const std::string& body, std::size_t& pos, char delimiter) {
    std::vector<std::string> fields;
    return ReadRecord(body, pos, delimiter, fields) &&
           fields == std::vector<std::string>{"name", "quantity"};
}

bool ParseQuantity(const std::string& text, int& quantity) {
    if (text.empty() || text.size() > 6) {
        return false;
    }
    for (char c : text) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    const auto parsed =
        std::from_chars(text.data(), text.data() + text.size(), quantity);
    return parsed.ec == std::errc{} &&
           parsed.ptr == text.data() + text.size() && quantity >= 1 &&
           quantity <= kMaxQuantity;
}

}  

ParseResult Parse(const std::string& body) {
    if (body.empty() || body.size() > kMaxBytes) {
        return Error(1, "Пустой файл или превышен лимит 1 MiB");
    }
    const std::size_t start = body.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    std::size_t pos = start;
    char delimiter = ';';
    if (!ReadHeader(body, pos, delimiter)) {
        delimiter = ',';
        pos = start;
        if (!ReadHeader(body, pos, delimiter)) {
            return Error(1, "Ожидаются два столбца: name;quantity");
        }
    }

    ParseResult result;
    std::vector<std::string> fields;
    std::size_t line = 2;
    while (pos < body.size()) {
        if (result.rows.size() == kMaxRows) {
            return Error(line, "Не более 1000 строк данных");
        }
        if (!ReadRecord(body, pos, delimiter, fields)) {
            return Error(
                line, "Некорректная строка CSV: нужны два поля без переносов");
        }
        int quantity = 0;
        if (!ParseQuantity(fields[1], quantity)) {
            return Error(line,
                         "quantity: требуется целое число от 1 до 100000");
        }
        result.rows.push_back({line++, std::move(fields[0]), quantity});
    }
    if (result.rows.empty()) {
        return Error(2, "Нет строк с товарами");
    }
    return result;
}

}  

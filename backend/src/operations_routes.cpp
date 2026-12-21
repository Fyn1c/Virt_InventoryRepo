#include "operations_routes.hpp"

#include <stdexcept>

#include "errors.h"
#include "operation_json.h"
#include "sql_queries.hpp"
#include "validation.h"

namespace {
using nlohmann::json;
using validation::ResponseContract;
struct MissingProduct {};
struct InsufficientStock {};
struct StockLimit {};
struct InvalidMove {};
struct CommentsUnavailable {};

std::int64_t ComputeStock(PGconn* conn, const std::string& id) {
    auto result =
        DbPool::ExecParamsTx(conn, sql_queries::product_stock, {id});
    if (!result.is_ok() || PQntuples(result.get()) != 1) {
        throw std::runtime_error("Stock query failed");
    }
    const auto stock = std::stoll(PQgetvalue(result.get(), 0, 0));
    if (stock < 0 || stock > validation::kMaxSafeInteger) {
        throw std::runtime_error("Invalid stored stock");
    }
    return stock;
}
}  // namespace

HttpResponse HandleCreateOperation(DbPool& db, int product_id,
                                   const std::string& raw_body) {
    const auto body = validation::ParseBody(raw_body);
    if (!body) {
        return ErrorResponse(
            ApiError::ValidationError({{"body", "Некорректный JSON"}}));
    }
    const auto checked = validation::ValidateOperationCreate(*body);
    if (!checked.result.ok()) {
        return ErrorResponse(ApiError::ValidationError(checked.result.errors));
    }
    const auto& request = checked.request;
    HttpResponse response;
    try {
        db.ExecTransaction([&](PGconn* conn) {
            const std::string id = std::to_string(product_id);
            auto lock =
                DbPool::ExecParamsTx(conn, sql_queries::product_lock, {id});
            if (!lock.is_ok()) {
                throw std::runtime_error("Product lock failed");
            }
            if (PQntuples(lock.get()) == 0) {
                throw MissingProduct{};
            }
            const std::string old_status = PQgetvalue(lock.get(), 0, 0);
            db_mapping::StatusFromDb(old_status);
            const auto stock = ComputeStock(conn, id);
            auto quantity = std::to_string(request.quantity);
            if (body->contains("comment")) {
                auto check = DbPool::ExecParamsTx(
                    conn, sql_queries::comment_enabled, {});
                if (!check.is_ok() || PQntuples(check.get()) != 1) {
                    throw std::runtime_error("Comment check failed");
                }
                if (std::string(PQgetvalue(check.get(), 0, 0)) != "t") {
                    throw CommentsUnavailable{};
                }
            }
            std::string type;
            std::string from;
            std::string to;
            switch (request.type) {
                case validation::OperationType::Income:
                    if (request.quantity >
                        validation::kMaxSafeInteger - stock) {
                        throw StockLimit{};
                    }
                    type = "in";
                    to = old_status;
                    if (stock == 0 &&
                        db_mapping::StatusFromDb(old_status) ==
                            db_mapping::ProductStatus::Given) {
                        to = db_mapping::StatusToDb(
                            db_mapping::ProductStatus::OnWarehouse);
                    }
                    break;
                case validation::OperationType::Expense:
                    if (request.quantity > stock) {
                        throw InsufficientStock{};
                    }
                    type = "out";
                    from = old_status;
                    to = db_mapping::StatusToDb(
                        stock - request.quantity == 0
                            ? db_mapping::ProductStatus::Given
                            : db_mapping::ProductStatus::OnWarehouse);
                    break;
                case validation::OperationType::Move:
                    if (stock == 0 ||
                        (body->contains("quantity") &&
                         request.quantity != stock)) {
                        throw InvalidMove{};
                    }
                    // The DB permits NULL for a status change without a
                    // quantity.
                    quantity = stock > 100000 ? "" : std::to_string(stock);
                    type = "move";
                    from = old_status;
                    to = db_mapping::StatusToDb(*request.target_status);
                    break;
            }
            if (to != old_status) {
                auto update = DbPool::ExecParamsTx(
                    conn, sql_queries::product_status, {to, id});
                if (!update.is_command_ok()) {
                    throw std::runtime_error("Status update failed");
                }
            }
            auto insert = DbPool::ExecParamsTx(
                conn, sql_queries::operation_create,
                {id, type, quantity, from, to});
            if (!insert.is_ok() || PQntuples(insert.get()) != 1) {
                throw std::runtime_error("Operation insert failed");
            }
            auto operation = OperationJson(insert.get());
            if (body->contains("comment")) {
                auto saved = DbPool::ExecParamsTx(
                    conn, sql_queries::comment_save,
                    {PQgetvalue(insert.get(), 0, 0),
                     body->at("comment").get<std::string>()});
                if (!saved.is_ok() || PQntuples(saved.get()) != 1) {
                    throw std::runtime_error("Comment save failed");
                }
                operation["comment"] = PQgetvalue(saved.get(), 0, 0);
            }
            response =
                JsonResponse(201, operation, ResponseContract::Operation);
        });
    } catch (const InvalidMove&) {
        return ErrorResponse(ApiError::ValidationError(
            {{"quantity",
              "Переместить можно только весь положительный остаток. Обновите "
              "карточку."}}));
    } catch (const CommentsUnavailable&) {
        return ErrorResponse(
            {503, "comments_unavailable", "Комментарии пока недоступны", {}});
    } catch (const MissingProduct&) {
        return ErrorResponse(ApiError::NotFound("Товар не найден"));
    } catch (const InsufficientStock&) {
        return ErrorResponse(ApiError::InsufficientStock(
            "Недостаточно товара на складе для списания"));
    } catch (const StockLimit&) {
        return ErrorResponse(ApiError::ValidationError(
            {{"quantity", "Превышен допустимый остаток"}}));
    }
    return response;
}

namespace {
struct Filters {
    int product = 0;
    std::string type;
};

bool ParseFilters(const std::string& query, Filters& filters) {
    if (query.empty()) {
        return true;
    }
    std::size_t start = 0;
    while (true) {
        const auto end = query.find('&', start);
        const auto pair = query.substr(start, end - start);
        const auto equal = pair.find('=');
        if (equal == std::string::npos) {
            return false;
        }
        auto key = validation::DecodeUrl(pair.substr(0, equal), true);
        auto value = validation::DecodeUrl(pair.substr(equal + 1), true);
        if (!key || !value) {
            return false;
        }
        if (*key == "productId" && filters.product == 0) {
            auto id = validation::ParseId(*value);
            if (!id) {
                return false;
            }
            filters.product = *id;
        } else if (*key == "type" && filters.type.empty()) {
            if (*value == "income") {
                filters.type = "in";
            } else if (*value == "write_down") {
                filters.type = "out";
            } else if (*value == "moving") {
                filters.type = "move";
            } else {
                return false;
            }
        } else {
            return false;
        }
        if (end == std::string::npos) {
            return true;
        }
        start = end + 1;
    }
}

std::string CsvCell(const json& value, bool user_text) {
    if (value.is_null()) {
        return "";
    }
    if (!value.is_string()) {
        return value.dump();
    }
    const auto text = value.get<std::string>();
    std::string cell = "\"";
    // Keep spreadsheet formulas inert, including after leading whitespace.
    const auto first = text.find_first_not_of(" ");
    if (user_text && first != std::string::npos &&
        std::string("=+-@").find(text[first]) != std::string::npos) {
        cell += '\'';
    }
    for (char c : text) {
        if (c == '"') {
            cell += '"';
        }
        cell += c;
    }
    return cell + '"';
}
}  // namespace

HttpResponse HandleListOperations(DbPool& db, const std::string& query,
                                  bool csv) {
    Filters filters;
    if (!ParseFilters(query, filters)) {
        return ErrorResponse(ApiError::ValidationError(
            {{"query", "Проверьте type и productId"}}));
    }
    auto result = db.ExecParams(
        sql_queries::operations_list,
        {std::to_string(filters.product), filters.type, csv ? "5001" : "0"});
    if (!result.is_ok()) {
        return ErrorResponse(ApiError::Internal());
    }
    if (csv && PQntuples(result.get()) > 5000) {
        return ErrorResponse(ApiError::ValidationError(
            {{"query", "Экспорт ограничен 5000 операциями. Уточните фильтры."}}));
    }
    json operations = json::array();
    std::string data =
        "\xEF\xBB\xBF"
        "id,productId,name,type,quantity,fromStatus,toStatus,createdAt,"
        "comment\r\n";
    for (int i = 0; i < PQntuples(result.get()); ++i) {
        auto op = OperationJson(result.get(), i);
        if (!csv) {
            operations.push_back(std::move(op));
            continue;
        }
        if (!validation::ValidateResponse(op, ResponseContract::Operation)
                 .ok()) {
            return ErrorResponse(ApiError::Internal());
        }
        for (const std::string key :
             {"id", "productId", "name", "type", "quantity", "fromStatus",
              "toStatus", "createdAt", "comment"}) {
            if (key != "id") {
                data += ',';
            }
            if (op.contains(key)) {
                data += CsvCell(op.at(key), key == "name" || key == "comment");
            }
        }
        data += "\r\n";
    }
    if (csv) {
        return {200, "text/csv; charset=utf-8", std::move(data)};
    }
    return JsonResponse(200, operations, ResponseContract::OperationList);
}
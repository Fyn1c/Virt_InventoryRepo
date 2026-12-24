#include "import_routes.h"

#include <chrono>
#include <mutex>
#include <set>
#include <stdexcept>

#include "csv_parser.h"
#include "errors.h"
#include "inventory_write.h"
#include "operation_json.h"
#include "request_budget.h"
#include "sql_queries.hpp"
#include "validation.h"

namespace {

using nlohmann::json;
using validation::ResponseContract;

struct ImportError {
    std::size_t line;
    std::string message;
};

HttpResponse RowError(std::size_t line, const std::string& message) {
    return ErrorResponse(
        ApiError::ValidationError({{"row." + std::to_string(line), message}}));
}

}  

HttpResponse HandleImportProducts(DbPool& db, const std::string& raw_body) {
    static std::mutex import_mutex;
    std::unique_lock<std::mutex> gate(import_mutex, std::try_to_lock);
    if (!gate.owns_lock()) {
        return ErrorResponse(
            {429, "rate_limited", "Импорт уже выполняется", {}});
    }
    auto parsed = csv::Parse(raw_body);
    if (!parsed.ok()) {
        return RowError(parsed.error_line, parsed.error);
    }
    std::set<std::string> names;
    for (auto& row : parsed.rows) {
        const auto checked =
            validation::ValidateProductCreate({{"name", row.name}});
        if (!checked.ok()) {
            return RowError(row.line, checked.errors.front().message);
        }
        row.name = validation::NormalizeName(row.name);
        if (validation::IsSpreadsheetFormula(row.name)) {
            return RowError(row.line, "Имя начинается с символа формулы Excel");
        }
        if (!names.insert(row.name).second) {
            return RowError(row.line, "Повторное наименование в файле");
        }
    }
    static RequestBudget imports(1);
    if (!imports.Take()) {
        return ErrorResponse(
            {429, "rate_limited", "Слишком много импортов", {}});
    }
    HttpResponse response;
    const auto deadline =
        std::chrono::steady_clock::now() + std::chrono::seconds(10);
    try {
        db.ExecTransaction([&](PGconn* conn) {
            inventory::LockProductNames(conn);
            int created = 0;
            int updated = 0;
            for (const auto& row : parsed.rows) {
                if (std::chrono::steady_clock::now() >= deadline) {
                    throw ImportError{row.line,
                                      "Импорт занял слишком много времени"};
                }
                auto existing = inventory::FindByName(conn, row.name);
                const int matches = PQntuples(existing.get());
                if (matches > 1) {
                    throw ImportError{row.line,
                                      "В базе несколько товаров с этим именем"};
                }
                std::string id;
                std::string old_status;
                if (matches == 0) {
                    auto inserted = inventory::CreateProduct(conn, row.name);
                    id = PQgetvalue(inserted.get(), 0, 0);
                    old_status = PQgetvalue(inserted.get(), 0, 2);
                    ++created;
                } else {
                    id = PQgetvalue(existing.get(), 0, 0);
                    old_status = PQgetvalue(existing.get(), 0, 1);
                    ++updated;
                }
                const auto stock = inventory::ComputeStock(conn, id);
                const auto status =
                    inventory::IncomeStatus(old_status, stock, row.quantity);
                if (!status) {
                    throw ImportError{
                        row.line,
                        "Максимальный остаток товара — 100000 единиц"};
                }
                if (*status != old_status) {
                    auto update = DbPool::ExecParamsTx(
                        conn, sql_queries::product_status, {*status, id});
                    if (!update.is_command_ok() ||
                        std::string(PQcmdTuples(update.get())) != "1") {
                        throw std::runtime_error("Status update failed");
                    }
                }
                auto operation = DbPool::ExecParamsTx(
                    conn, sql_queries::operation_create,
                    {id, "in", std::to_string(row.quantity), "", *status});
                if (!operation.is_ok() || PQntuples(operation.get()) != 1 ||
                    !validation::ValidateResponse(
                         OperationJson(operation.get()),
                         ResponseContract::Operation)
                         .ok()) {
                    throw std::runtime_error("Import operation failed");
                }
            }
            if (std::chrono::steady_clock::now() >= deadline) {
                throw ImportError{parsed.rows.back().line,
                                  "Импорт занял слишком много времени"};
            }
            response = JsonResponse(200,
                                    {{"imported", created + updated},
                                     {"created", created},
                                     {"updated", updated}},
                                    ResponseContract::ImportResult);
        });
    } catch (const ImportError& error) {
        return RowError(error.line, error.message);
    }
    return response;
}

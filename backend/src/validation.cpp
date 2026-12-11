#include "../include/validation.h"

#include <algorithm>

namespace validation {

namespace {

std::string trim(const std::string& s) {
	const char* ws = " \t\n\r";
	const auto b = s.find_first_not_of(ws);
	if (b == std::string::npos) {
		return "";
	}
	const auto e = s.find_last_not_of(ws);
	return s.substr(b, e - b + 1);
}

std::size_t utf8Length(const std::string& s) {
	std::size_t length = 0;

	for (unsigned char c : s) {
		if ((c & 0xC0) != 0x80) {
			++length;
		}
	}

	return length;
}

std::optional<std::int64_t> extractQuantity(const nlohmann::json& j) {
	if (j.is_number_unsigned()) {
		const auto v = j.get<std::uint64_t>();

		if (v < static_cast<std::uint64_t>(kQuantityMin) ||
			v > static_cast<std::uint64_t>(kQuantityMax)) {
			return std::nullopt;
		}

		return static_cast<std::int64_t>(v);
	}

	if (!j.is_number_integer()) {
		return std::nullopt;
	}

	const auto v = j.get<std::int64_t>();

	if (v < kQuantityMin || v > kQuantityMax) {
		return std::nullopt;
	}

	return v;
}

}  // namespace

std::string normalizeName(const std::string& name) { return trim(name); }

void Result::add(const std::string& field, const std::string& message) {
	errors.push_back({field, message});
}

const std::vector<int>& storageStatuses() {
	static const std::vector<int> v = {1, 2, 3};
	return v;
}

const std::vector<std::string>& operationTypes() {
	static const std::vector<std::string> v = {"приход", "расход",
											   "перемещение"};
	return v;
}

bool isStorageStatus(int s) {
	return db_mapping::parseStatusId(s).has_value();
}

bool isOperationType(const std::string& s) {
	const auto& v = operationTypes();
	return std::find(v.begin(), v.end(), s) != v.end();
}

std::optional<OperationType> parseOperationType(const std::string& s) {
	if (s == "приход" || s == "income") {
		return OperationType::Income;
	}
	if (s == "расход" || s == "write_down") {
		return OperationType::Expense;
	}
	if (s == "перемещение" || s == "moving") {
		return OperationType::Move;
	}
	return std::nullopt;
}

std::string toString(OperationType t) {
	switch (t) {
		case OperationType::Income:
			return "приход";
		case OperationType::Expense:
			return "расход";
		case OperationType::Move:
			return "перемещение";
	}
	return "";
}

Result validateProductCreate(const nlohmann::json& body) {
	Result r;

	if (!body.is_object()) {
		r.add("body", "тело запроса должно быть JSON-объектом");
		return r;
	}

	if (!body.contains("name")) {
		r.add("name", "наименование обязательно");
		return r;
	}

	if (!body["name"].is_string()) {
		r.add("name", "наименование должно быть строкой");
		return r;
	}

	const std::string name = normalizeName(body["name"].get<std::string>());

	if (name.empty()) {
		r.add("name", "наименование не может быть пустым");
	} else if (name.find('\0') != std::string::npos) {
		r.add("name", "Недопустимый нулевой символ");
	} else if (utf8Length(name) > kNameMaxLength) {
		r.add("name", "наименование не более 200 символов");
	}

	return r;
}

OperationValidation validateOperationCreate(const nlohmann::json& body) {
	OperationValidation out;
	Result& r = out.result;

	if (!body.is_object()) {
		r.add("body", "тело запроса должно быть JSON-объектом");
		return out;
	}

	if (!body.contains("type") || !body["type"].is_string()) {
		r.add("type", "тип операции обязателен и должен быть строкой");
		return out;
	}

	const auto parsedType = parseOperationType(body["type"].get<std::string>());
	if (!parsedType.has_value()) {
		r.add("type", "тип должен быть одним из: приход, расход, перемещение");
		return out;
	}
	out.request.type = *parsedType;
	if (body.contains("quantity")) {
		const auto q = extractQuantity(body["quantity"]);
		if (!q.has_value()) {
			r.add("quantity",
				  "количество должно быть целым числом от 1 до 100000");
		} else {
			out.request.quantity = *q;
		}
	} else if (out.request.type == OperationType::Move) {
		out.request.quantity = 1;
	} else {
		r.add("quantity", "количество обязательно");
	}
	if (out.request.type == OperationType::Move) {
		if (!body.contains("targetStatus") || body["targetStatus"].is_null()) {
			r.add("targetStatus",
				  "для перемещения обязательно указать новый статус");
		} else {
			const auto& value = body["targetStatus"];
			std::optional<db_mapping::ProductStatus> status;
			if (value.is_number_integer()) {
				if (value == 1) status = db_mapping::ProductStatus::OnWarehouse;
				if (value == 2) status = db_mapping::ProductStatus::Given;
				if (value == 3) status = db_mapping::ProductStatus::Reserved;
			} else if (value.is_string()) {
				status = db_mapping::parseLegacyStatus(value.get<std::string>());
			}
			if (!status) r.add("targetStatus", "Expected status ID 1, 2 or 3");
			else out.request.targetStatus = status;
		}
	} else {
		if (body.contains("targetStatus") && !body["targetStatus"].is_null()) {
			r.add("targetStatus",
				  "targetStatus допустим только для типа «перемещение»");
		}
	}

	return out;
}

}  

namespace validation {
namespace {
using json = nlohmann::json;
constexpr std::int64_t kMaxSafeInteger = 9007199254740991LL;
bool integer(const json& v, std::int64_t min, std::int64_t max) {
	if (!v.is_number_integer()) return false;
	if (v.is_number_unsigned()) {
		const auto n = v.get<std::uint64_t>();
		return n <= static_cast<std::uint64_t>(max) && n >= static_cast<std::uint64_t>(min);
	}
	const auto n = v.get<std::int64_t>();
	return n >= min && n <= max;
}
bool text(const json& v) {
	return v.is_string() && !trim(v.get<std::string>()).empty() && v.get<std::string>().find('\0') == std::string::npos;
}
bool timestamp(const json& v) {
	if (!text(v)) return false;
	const auto s = v.get<std::string>();
	// SQL emits UTC ISO timestamps, optionally with microseconds.
	if (s.size() != 20 && s.size() != 27) return false;
	if (s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':' || s[16] != ':' || s.back() != 'Z') return false;
	for (std::size_t i = 0; i + 1 < s.size(); ++i) {
		if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16) continue;
		if (i == 19 && s.size() == 27) { if (s[i] != '.') return false; continue; }
		if (s[i] < '0' || s[i] > '9') return false;
	}
	const int year = std::stoi(s.substr(0,4)), month = std::stoi(s.substr(5,2)), day = std::stoi(s.substr(8,2));
	if (year < 1 || month < 1 || month > 12) return false;
	const int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
	const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
	return day >= 1 && day <= days[month-1] + (month == 2 && leap) && std::stoi(s.substr(11,2)) <= 23 && std::stoi(s.substr(14,2)) <= 59 && std::stoi(s.substr(17,2)) <= 59;
}
void require(Result& r, bool ok, const std::string& field) {
	if (!ok) r.add(field, "Invalid response field");
}
const json& field(const json& j, const char* key) {
	static const json missing(json::value_t::discarded);
	if (!j.is_object()) return missing;
	auto it = j.find(key);
	return it == j.end() ? missing : *it;
}
void alias(Result& r, const json& j, const char* a, const char* b) {
	require(r, j.contains(a) && j.contains(b) && j[a] == j[b], a);
}
void checkOperation(Result& r, const json& j) {
	if (!j.is_object()) { r.add("operation", "Expected object"); return; }
	require(r, integer(field(j,"id"),1,kMaxSafeInteger), "id");
	require(r, integer(field(j,"productId"),1,2147483647), "productId");
	require(r, text(field(j,"productName")), "productName");
	require(r, text(field(j,"name")), "name");
	alias(r,j,"productName","name");
	require(r, timestamp(field(j,"createdAt")), "createdAt");
	alias(r,j,"createdAt","date");
	const auto& t = field(j,"type");
	const bool move = t == "moving";
	const bool income = t == "income";
	const bool expense = t == "write_down";
	require(r, move || t == "income" || t == "write_down", "type");
	const auto& q = field(j,"quantity");
	require(r, integer(q,kQuantityMin,kQuantityMax) || (move && q.is_null()), "quantity");
	if (move) {
		for (const char* k : {"status","statusId","resultStatus","previousStatus","fromStatus","toStatus","targetStatus"}) {
			require(r, integer(field(j,k),1,3), k);
		}
	} else if (income) {
		require(r, field(j,"previousStatus").is_null(), "previousStatus");
		require(r, field(j,"fromStatus").is_null(), "fromStatus");
		for (const char* k : {"status","statusId","resultStatus","toStatus","targetStatus"}) {
			const auto& v = field(j,k);
			require(r, v.is_null() || integer(v,1,3), k);
		}
	} else if (expense) {
		for (const char* k : {"status","statusId","resultStatus","toStatus","targetStatus"}) {
			require(r, field(j,k).is_null(), k);
		}
		for (const char* k : {"previousStatus","fromStatus"}) {
			const auto& v = field(j,k);
			require(r, v.is_null() || integer(v,1,3), k);
		}
	}
	for (const char* k : {"statusId","resultStatus","toStatus","targetStatus"}) alias(r,j,"status",k);
	alias(r,j,"previousStatus","fromStatus");
}
void checkProduct(Result& r, const json& j, bool operations) {
	if (!j.is_object()) { r.add("product", "Expected object"); return; }
	require(r, integer(field(j,"id"),1,2147483647), "id");
	const auto& name = field(j,"name");
	require(r, text(name) && utf8Length(name.get<std::string>()) <= kNameMaxLength, "name");
	for (const char* k : {"status","statusId"}) require(r, integer(field(j,k),1,3), k);
	alias(r,j,"status","statusId");
	for (const char* k : {"stock","remains"}) require(r, integer(field(j,k),0,kMaxSafeInteger), k);
	alias(r,j,"stock","remains");
	require(r, timestamp(field(j,"createdAt")), "createdAt");
	require(r, field(j,"actions").is_string(), "actions");
	if (operations) {
		const auto& ops = field(j,"operations");
		if (!ops.is_array()) { r.add("operations","Expected array"); return; }
		for (const auto& o : ops) {
			checkOperation(r,o);
			require(r, o.is_object() && o.contains("productId") && j.contains("id") && o["productId"] == j["id"], "operations.productId");
			require(r, o.is_object() && o.contains("productName") && j.contains("name") && o["productName"] == j["name"], "operations.productName");
		}
	}
}
}
Result validateResponse(const nlohmann::json& j, ResponseContract contract) {
	Result r;
	switch (contract) {
		case ResponseContract::Product: checkProduct(r,j,false); break;
		case ResponseContract::ProductWithOperations: checkProduct(r,j,true); break;
		case ResponseContract::Operation: checkOperation(r,j); break;
		case ResponseContract::ProductList:
		case ResponseContract::OperationList:
			if (!j.is_array()) r.add("body","Expected array");
			else for (const auto& v : j) {
				if (contract == ResponseContract::ProductList) checkProduct(r,v,false);
				else checkOperation(r,v);
			}
			break;
		case ResponseContract::Statuses: {
			const auto& a = field(j,"statuses");
			require(r, a.is_array() && a.size() == 3 && integer(a[0],1,1) && integer(a[1],2,2) && integer(a[2],3,3), "statuses");
			break;
		}
		case ResponseContract::Error:
			require(r,text(field(j,"code")),"code");
			require(r,text(field(j,"message")),"message");
			if (j.contains("fields")) {
				if (!j["fields"].is_array()) r.add("fields","Expected array");
				else for (const auto& f : j["fields"]) {
					require(r,text(field(f,"field")),"fields.field");
					require(r,text(field(f,"message")),"fields.message");
				}
			}
			break;
	}
	return r;
}
std::string checkedDump(const json& j, ResponseContract contract) {
	const auto result = validateResponse(j,contract);
	if (!result.ok()) throw std::runtime_error("Invalid API response: " + result.errors.front().field);
	return j.dump();
}
}

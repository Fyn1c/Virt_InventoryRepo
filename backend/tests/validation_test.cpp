#include "validation.h"
#include <stdexcept>
using nlohmann::json;
void check(bool value){if(!value)throw std::runtime_error("validation test failed");}
int main(){
	check(!validation::validateProductCreate({{"name"," "}}).ok());
	std::string name;for(int i=0;i<200;++i)name+="я";
	check(validation::validateProductCreate({{"name",name}}).ok());
	check(!validation::validateProductCreate({{"name",name+"я"}}).ok());
	check(!validation::validateProductCreate({{"name",std::string("a\0b",3)}}).ok());
	for(auto q:{json(0),json(-1),json(1.5),json(100001)})check(!validation::validateOperationCreate({{"type","приход"},{"quantity",q}}).result.ok());
	check(validation::validateOperationCreate({{"type","приход"},{"quantity",100000}}).result.ok());
	check(!validation::validateOperationCreate({{"type","перемещение"},{"targetStatus","bad"}}).result.ok());
	using validation::ResponseContract;
	using validation::validateResponse;
	for (auto v : {json(1),json(2),json(3),json("На складе"),json("Выдано"),json("В резерве")}) {
		check(validation::validateOperationCreate({{"type","moving"},{"quantity",1},{"targetStatus",v}}).result.ok());
	}
	for (auto v : {json(0),json(4),json(1.0),json(true),json("1"),json(nullptr)}) {
		check(!validation::validateOperationCreate({{"type","moving"},{"quantity",1},{"targetStatus",v}}).result.ok());
	}
	json p = {{"id",1},{"name","Chair"},{"status",1},{"statusId",1},
		{"stock",7},{"remains",7},{"createdAt","2026-12-08T10:00:00Z"},{"actions",""}};
	check(validateResponse(p,ResponseContract::Product).ok());
	auto bad = p; bad["status"] = "на складе";
	check(!validateResponse(bad,ResponseContract::Product).ok());
	bad = p; bad["remains"] = 8;
	check(!validateResponse(bad,ResponseContract::Product).ok());
	bad = p; bad.erase("id");
	check(!validateResponse(bad,ResponseContract::Product).ok());
	json op = {{"id",2},{"productId",1},{"productName","Chair"},{"name","Chair"},
		{"type","moving"},{"quantity",2},{"createdAt","2026-12-08T10:00:00.123456Z"},
		{"date","2026-12-08T10:00:00.123456Z"},{"status",3},{"statusId",3},
		{"resultStatus",3},{"toStatus",3},{"targetStatus",3},{"previousStatus",1},{"fromStatus",1}};
	check(validateResponse(op,ResponseContract::Operation).ok());
	bad = op; bad["targetStatus"] = "в резерве";
	check(!validateResponse(bad,ResponseContract::Operation).ok());
	op["quantity"] = nullptr;
	check(validateResponse(op,ResponseContract::Operation).ok());
	p["operations"] = json::array({op});
	check(validateResponse(p,ResponseContract::ProductWithOperations).ok());
	p["operations"][0]["productId"] = 2;
	check(!validateResponse(p,ResponseContract::ProductWithOperations).ok());
	check(validateResponse({{"statuses",json::array({1,2,3})}},ResponseContract::Statuses).ok());
	check(!validateResponse({{"statuses",json::array({"1",2,3})}},ResponseContract::Statuses).ok());
	check(validateResponse({{"code","internal_error"},{"message","Error"}},ResponseContract::Error).ok());
	check(!validateResponse({{"code","internal_error"}},ResponseContract::Error).ok());
}

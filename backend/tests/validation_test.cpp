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
}

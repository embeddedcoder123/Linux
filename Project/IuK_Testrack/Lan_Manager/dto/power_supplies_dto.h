#ifndef POWER_SUPPLIES_DTO_H
#define POWER_SUPPLIES_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class PowerSuppliesDto : public oatpp::DTO {

    DTO_INIT(PowerSuppliesDto, DTO)

    DTO_FIELD_INFO(id) {
        info->description = "id of the item";
    }
    DTO_FIELD(Int32, id);

    DTO_FIELD_INFO(name) {
        info->description = "name of the item";
    }
    DTO_FIELD(String, name);

    DTO_FIELD_INFO(voltage) {
        info->description = "voltage of the item";
    }
    DTO_FIELD(Int32, voltage);

    DTO_FIELD_INFO(current) {
        info->description = "current of the item";
    }
    DTO_FIELD(Int32, current);

    DTO_FIELD_INFO(isControllable) {
        info->description = "isControllable of the item";
    }
    DTO_FIELD(Boolean, isControllable);
};

#include OATPP_CODEGEN_END(DTO)

#endif /* POWER_SUPPLIES_DTO_H */

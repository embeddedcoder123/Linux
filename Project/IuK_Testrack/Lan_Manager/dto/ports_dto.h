#ifndef PORTS_DTO_H
#define PORTS_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class PortsDto : public oatpp::DTO {

    DTO_INIT(PortsDto, DTO)

    DTO_FIELD_INFO(deviceName) {
        info->description = "deviceName";
    }
    DTO_FIELD(String, deviceName);

    DTO_FIELD_INFO(powerSupplyId) {
        info->description = "powerSupplyId";
    }
    DTO_FIELD(UInt16, powerSupplyId);

    DTO_FIELD_INFO(eFuse) {
        info->description = "eFuse";
    }
    DTO_FIELD(String, eFuse);

    DTO_FIELD_INFO(clampSelection) {
        info->description = "clampSelection";
    }
    DTO_FIELD(String, clampSelection);

    DTO_FIELD_INFO(uMessStatus) {
        info->description = "uMessStatus";
    }
    DTO_FIELD(Boolean, uMessStatus);

};

#include OATPP_CODEGEN_END(DTO)

#endif /* PORTS_DTO_H */

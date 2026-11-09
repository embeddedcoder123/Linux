#ifndef SYSTEM_INFO_DTO_H
#define SYSTEM_INFO_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class SystemInfoDto : public oatpp::DTO {

    DTO_INIT(SystemInfoDto, DTO)

    DTO_FIELD_INFO(name) {
        info->description = "Name of the element";
    }
    DTO_FIELD(String, name);

    DTO_FIELD_INFO(value) {
        info->description = "Value of the element";
    }
    DTO_FIELD(String, value);
};

#include OATPP_CODEGEN_END(DTO)

#endif /* SYSTEM_INFO_DTO_H */

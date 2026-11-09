#ifndef MAYDAY_STATUS_DTO_H
#define MAYDAY_STATUS_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class MaydaystatusDto : public oatpp::DTO {

    DTO_INIT(MaydaystatusDto, DTO)

    DTO_FIELD_INFO(green) {
        info->description = "Blinking status of green LED.";
    }
    DTO_FIELD(String, green);

    DTO_FIELD_INFO(red) {
        info->description = "Blinking status of red LED.";
    }
    DTO_FIELD(String, red);

};

#include OATPP_CODEGEN_END(DTO)

#endif /* MAYDAY_STATUS_DTO_H */

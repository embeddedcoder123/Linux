#ifndef FLAPS_DTO_H
#define FLAPS_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class FlapsDto : public oatpp::DTO {

    DTO_INIT(FlapsDto, DTO)

    DTO_FIELD_INFO(Bonnet) {
        info->description = "status of the Bonnet";
    }
    DTO_FIELD(Boolean, Bonnet);

    DTO_FIELD_INFO(Door_DR) {
        info->description = "status of the Door_DR";
    }
    DTO_FIELD(Boolean, Door_DR);

    DTO_FIELD_INFO(Door_DR_rear) {
        info->description = "status of the Door_DR_rear";
    }
    DTO_FIELD(Boolean, Door_DR_rear);

    DTO_FIELD_INFO(Door_PA) {
        info->description = "status of the Door_PA";
    }
    DTO_FIELD(Boolean, Door_PA);

    DTO_FIELD_INFO(Door_PA_rear) {
        info->description = "status of the Door_PA_rear";
    }
    DTO_FIELD(Boolean, Door_PA_rear);

    DTO_FIELD_INFO(Rear_Screen) {
        info->description = "status of the Rear_Screen";
    }
    DTO_FIELD(Boolean, Rear_Screen);

    DTO_FIELD_INFO(Tailgate) {
        info->description = "status of the Tailgate";
    }
    DTO_FIELD(Boolean, Tailgate);

    DTO_FIELD_INFO(status) {
        info->description = "status of the flaps";
    }
    DTO_FIELD(Boolean, status);

};

#include OATPP_CODEGEN_END(DTO)

#endif /* FLAPS_DTO_H */

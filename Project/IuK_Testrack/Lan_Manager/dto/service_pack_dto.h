#ifndef SERVICEPACK_DTO_H
#define SERVICEPACK_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class ServicepackDto : public oatpp::DTO {

    DTO_INIT(ServicepackDto, DTO)

    DTO_FIELD_INFO(status) {
        info->description = "Get service pack";
    }
    DTO_FIELD(String, status);

};

#include OATPP_CODEGEN_END(DTO)

#endif /* SERVICEPACK_DTO_H */

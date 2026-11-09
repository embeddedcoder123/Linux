#ifndef IOS_IDS_DTO_H
#define IOS_IDS_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class IosidDto : public oatpp::DTO {

    DTO_INIT(IosidDto, DTO)

    DTO_FIELD_INFO(status) {
        info->description = "Get ios id";
    }
    DTO_FIELD(String, status);

};

#include OATPP_CODEGEN_END(DTO)

#endif /* IO_IDS_DTO_H */

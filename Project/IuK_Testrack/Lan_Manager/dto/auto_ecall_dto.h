#ifndef AUTOECALL_DTO_H
#define AUTOECALL_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class autoEcallDto : public oatpp::DTO {

    DTO_INIT(autoEcallDto, DTO)

    DTO_FIELD_INFO(crashSignal) {
        info->description = "crashSignal";
    }
    DTO_FIELD(String, crashSignal);

};

#include OATPP_CODEGEN_END(DTO)

#endif /* AUTOECALL_DTO_H */

#ifndef TIME_DTO_H
#define TIME_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class TimeDto : public oatpp::DTO {

    DTO_INIT(TimeDto, DTO)

    DTO_FIELD_INFO(date) {
        info->description = "date in rfc-3339 format";
    }
    DTO_FIELD(String, date);

    DTO_FIELD_INFO(time) {
        info->description = "time in rfc-3339 format";
    }
    DTO_FIELD(String, time);
};

#include OATPP_CODEGEN_END(DTO)

#endif /* TIME_DTO_H */

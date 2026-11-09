#ifndef CUSTOM_TEXT_DTO_H
#define CUSTOM_TEXT_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class CustomTextDto : public oatpp::DTO {

    DTO_INIT(CustomTextDto, DTO)

    DTO_FIELD_INFO(customText) {
        info->description = "Returns any customer`s text.";
    }
    DTO_FIELD(String, customText);
};

#include OATPP_CODEGEN_END(DTO)

#endif /* CUSTOM_TEXT_DTO_H */

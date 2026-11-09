#ifndef BenchBookDto_hpp
#define BenchBookDto_hpp

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class BenchBookingDto : public oatpp::DTO {
    DTO_INIT(BenchBookingDto, DTO)

    DTO_FIELD(Boolean, status);
    DTO_FIELD(String, message);
};

#include OATPP_CODEGEN_END(DTO)

#endif

#ifndef FLASH_SERVICE_H
#define FLASH_SERVICE_H

#include "../dto/status_dto.h"

#include "oatpp/web/protocol/http/Http.hpp"
#include "oatpp/core/macro/component.hpp"

#define FLASHMODE() ({\
    if (FlashService::get_flashmode()) {\
        return createDtoResponse(Status::CODE_500, FlashService::get_error_status());\
    }\
  })

class FlashService {
public:
    FlashService() = delete;
    static void set_flashmode(const bool status);
    static bool get_flashmode();
    static oatpp::Object<StatusDto> get_error_status();

private:
    static bool is_flashmode;
};

#endif /* FLASH_SERVICE_H */

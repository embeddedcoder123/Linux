#include "flash_service.h"
#include <iostream>
bool FlashService::is_flashmode = false;

void FlashService::set_flashmode(const bool status){
    is_flashmode = status;
}

bool FlashService::get_flashmode() {
    return is_flashmode;
}

oatpp::Object<StatusDto> FlashService::get_error_status(){
    auto status = StatusDto::createShared();
    status->status = "ERROR";
    status->code = 500;
    status->message = "This command is suspended when flashmode is activated.";
    return status;
}

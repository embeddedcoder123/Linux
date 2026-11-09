#ifndef TRIGGER_BUTTON_CONTROLLER_H
#define TRIGGER_BUTTON_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class TriggerButtonController : public oatpp::web::server::api::ApiController {
public:
    TriggerButtonController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<TriggerButtonController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<TriggerButtonController>(objectMapper);
    }

    ENDPOINT_INFO(triggerButton) {
        info->summary = "Trigger button with this id.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_501, "application/json");
    }

    ENDPOINT("POST", "/api/triggerButton/{id}", triggerButton, PATH(oatpp::UInt8, id)) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto status = StatusDto::createShared();
        LOG("Trigger button with id: %d", *(id.get()))
        switch(*(id.get())) {
            case 1:
                if(peripherals_service.trigger_button(*(id.get()))){
                    status->code = 204;
                } else {
                    status->status = "Internal Server Error";
                    status->code = 500;
                    status->message = "Cannot establish connection to peripherals service!";
                }
                break;
            default:
                LOG("Invalid value")
                status->status = "Not implemented";
                status->code = 501;
                status->message = "Button with such id is not implemented!";
        }

        if(204 == status->code) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status(*(status->code), status->status->c_str()), status);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* TRIGGER_BUTTON_CONTROLLER_H */

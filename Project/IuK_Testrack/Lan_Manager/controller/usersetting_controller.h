#ifndef USERSETTING_CONTROLLER_H
#define USERSETTING_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)


class UsersettingController : public oatpp::web::server::api::ApiController {
public:
    UsersettingController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

    public:
    static std::shared_ptr<UsersettingController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<UsersettingController>(objectMapper);
    }

    ENDPOINT_INFO(postusersettingsave) {
        info->summary = "Persists CAN buses names and lists of CAN messages for all buses.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/userSettings/save", postusersettingsave) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.usersetting_save_post();
        if(204 == *(result->code)) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }

ENDPOINT_INFO(postusersettingapply) {
        info->summary = "Restore CAN buses names and lists of CAN messages for all buses from files.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/userSettings/apply", postusersettingapply) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.usersetting_apply_post();
        if(204 == *(result->code)) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postusersettingreset) {
        info->summary = "Reset CAN buses names and lists of CAN messages for all buses.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/userSettings/reset", postusersettingreset) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.usersetting_reset_post();
        if(204 == *(result->code)) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* USERSETTING_CONTROLLER_H */


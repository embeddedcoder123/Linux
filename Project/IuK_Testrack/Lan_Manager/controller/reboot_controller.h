#ifndef REBOOT_CONTROLLER_H
#define REBOOT_CONTROLLER_H

#include "../service/system_monitor_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class rebootController : public oatpp::web::server::api::ApiController {
public:
    rebootController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    SystemMonitorService system_monitor_service;

public:
    static std::shared_ptr<rebootController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<rebootController>(objectMapper);
    }

    ENDPOINT_INFO(postreboot) {
        info->summary = "Reboot testbench. Before this all ports will be turned off. This may take several seconds.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/reboot", postreboot) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = system_monitor_service.reboot_post();
        if(204 == result->code) {
            response = createResponse(Status::CODE_204, "Command accepted.");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* REBOOT_CONTROLLER_H */

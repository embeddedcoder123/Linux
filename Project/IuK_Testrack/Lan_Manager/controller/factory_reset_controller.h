#ifndef FACTORY_RESET_CONTROLLER_H
#define FACTORY_RESET_CONTROLLER_H

#include "../service/system_monitor_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class factoryresetController : public oatpp::web::server::api::ApiController {
public:
    factoryresetController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    SystemMonitorService system_monitor_service;

public:
    static std::shared_ptr<factoryresetController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<factoryresetController>(objectMapper);
    }

    ENDPOINT_INFO(postfactoryreset) {
        info->summary = "Resets all persisted information to default values.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/factory_reset", postfactoryreset) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = system_monitor_service.factory_reset_post();
        if(204 == result->code) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* FACTORY_RESET_CONTROLLER_H */

#ifndef SYSTEM_INFO_CONTROLLER_H
#define SYSTEM_INFO_CONTROLLER_H

#include "../service/system_monitor_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class systeminfoController : public oatpp::web::server::api::ApiController {
public:
    systeminfoController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    SystemMonitorService system_monitor_service;

public:
    static std::shared_ptr<systeminfoController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<systeminfoController>(objectMapper);
    }

    ENDPOINT_INFO(getSystemInfo) {
        info->summary = "Returns list of crucial information about the system.";

        info->addResponse<oatpp::List<oatpp::Object<SystemInfoDto>>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/getSystemInfo", getSystemInfo) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        oatpp::List<oatpp::Object<SystemInfoDto>> result = system_monitor_service.system_info_get();
        if(result->empty()) {
            auto status = StatusDto::createShared();
            status->code = 500;
            status->status = "Internal Server Error";
            status->message = "Cannot establish connection to System Monitor service.";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response =  createDtoResponse(Status::CODE_200, result);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* SYSTEM_INFO_CONTROLLER_H */

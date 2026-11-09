#ifndef TIME_SYNC_H
#define TIME_SYNC_H

#include "../service/system_monitor_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class TimeSyncController : public oatpp::web::server::api::ApiController {
public:
    TimeSyncController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    SystemMonitorService system_monitor_service;

public:
    static std::shared_ptr<TimeSyncController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<TimeSyncController>(objectMapper);
    }

    ENDPOINT_INFO(getTime) {
        info->summary = "Returns time set on TB ECU.";

        info->addResponse<Object<TimeDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/time", getTime) {
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = system_monitor_service.get_time();
        if(result->date && result->time) {
            response = createDtoResponse(Status::CODE_200, result);
        } else {
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 500;
            status->message = "Cannot get Testbench time!";
            response = createDtoResponse(Status::CODE_500, status);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(setTime) {
        info->summary = "Set time in rfc-3339 format";

        info->addConsumes<Object<TimeDto>>("application/json");

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
    }

    ENDPOINT("PUT", "/api/time", setTime, BODY_DTO(Object<TimeDto>, dto)) {
        system_monitor_service.set_time(dto);

        auto response = createResponse(Status::CODE_204, "");
        response->putHeader(Header::CONTENT_TYPE, "application/json");
        CorsHeader::add(response);
        return response;
    }

};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* TIME_SYNC_H */

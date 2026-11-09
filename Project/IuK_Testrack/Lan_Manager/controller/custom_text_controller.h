#ifndef CUSTOM_TEXT_CONTROLLER_H
#define CUSTOM_TEXT_CONTROLLER_H

#include "../service/system_monitor_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class CustomTextController : public oatpp::web::server::api::ApiController {
public:
    CustomTextController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    SystemMonitorService system_monitor_service;

public:
    static std::shared_ptr<CustomTextController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<CustomTextController>(objectMapper);
    }

    ENDPOINT_INFO(getCustomText) {
        info->summary = "Returns any customer`s text.";

        info->addResponse<Object<CustomTextDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/customtext", getCustomText) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        oatpp::Object<CustomTextDto> result = system_monitor_service.custom_text_get();
        if(result->customText == nullptr) {
            auto errorStatus = StatusDto::createShared();
            errorStatus->status = "Internal server error";
            errorStatus->code = 500;
            errorStatus->message = "Cannot establish connection to System Monitor service.";
            response = createDtoResponse(Status::CODE_500, errorStatus);
        } else {
            response = createDtoResponse(Status::CODE_200, result);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(putCustomText) {
        info->summary = "Updates customer`s text.";

        info->addConsumes<Object<CustomTextDto>>("application/json");

        info->addResponse<Object<CustomTextDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/customtext", putCustomText, BODY_DTO(Object<CustomTextDto>, dto)) {
        FLASHMODE();
        auto result = system_monitor_service.custom_text_update(dto);
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(200 == result->code) {
            dto->customText = result->message;
            response = createDtoResponse(Status::CODE_200, dto);
        }else if(500 == result->code) {
            response = createDtoResponse(Status::CODE_500, result);
        } else {
            result->status = "Cannot find resource!";
            response = createDtoResponse(Status::CODE_404, result);
    	}
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* CUSTOM_TEXT_CONTROLLER_H */

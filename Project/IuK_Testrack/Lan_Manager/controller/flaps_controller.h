#ifndef FLAPS_CONTROLLER_H
#define FLAPS_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

//#define LOG(...) OATPP_LOGD("CAN Controller: ", __VA_ARGS__)

class FlapsController : public oatpp::web::server::api::ApiController {
public:
    FlapsController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

    public:
    static std::shared_ptr<FlapsController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<FlapsController>(objectMapper);
    }

        ENDPOINT_INFO(getflaps) {
        info->summary = "Returns information about flaps.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/flaps", getflaps) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.flaps_get();
        if(result.empty()) {
            auto errorStatus = StatusDto::createShared();
            errorStatus->status = "Internal server error";
            errorStatus->code = 500;
            errorStatus->message = "Cannot establish connection to Peripheral service.";
            response = createDtoResponse(Status::CODE_500, errorStatus);
        } else {
            response = createResponse(Status::CODE_200, result.c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(putflaps) {
        info->summary = "Updates flaps status. It is possible to change all, multiple or only one flap. Even empty list is allowed, in this case nothing will be changed.";

        info->addConsumes<Object<FlapsDto>>("application/json");

        info->addResponse<Object<FlapsDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/flaps", putflaps, BODY_STRING(oatpp::String, body)) {
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result;

        if(peripherals_service.flaps_update(body->std_str(), result)) {
            response = createResponse(Status::CODE_200, result.c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        } else {
            auto errorStatus = StatusDto::createShared();
            errorStatus->status = "Internal server error";
            errorStatus->code = 500;
            errorStatus->message = "Cannot establish connection to Peripheral service.";
            response = createDtoResponse(Status::CODE_500, errorStatus);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* FLAPS_CONTROLLER_H */

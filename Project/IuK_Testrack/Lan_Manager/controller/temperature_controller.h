#ifndef TEMPERATURE_CONTROLLER_H
#define TEMPERATURE_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class TemperatureController : public oatpp::web::server::api::ApiController {
public:
    TemperatureController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

    public:
    static std::shared_ptr<TemperatureController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<TemperatureController>(objectMapper);
    }

    ENDPOINT_INFO(gettemperature) {
        info->summary = "Returns the temperature of the exterior temperature sensor.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/temperature", gettemperature) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        int32_t result = peripherals_service.temperature_get();
        if(result > 50) {
            auto status = StatusDto::createShared();
            status->code = 500;
            status->status = "Internal Server Error";
            status->message = "Cannot establish connection to peripheral service.";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200, std::to_string(result).c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(puttemperature) {
        info->summary = "Set the temperature of the exterior temperature sensor. The newly set temperature is returned.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/temperature", puttemperature,
                        BODY_STRING(oatpp::String, temperature)) {
        FLASHMODE();
        OATPP_LOGD("TemperatureController", "temperature=%s", temperature->c_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        int32_t temp = std::stoi(temperature->std_str());
        if (temp >= -40 && temp <= 50) {
            int32_t result = peripherals_service.temperature_update(temp);
            if(result > 50) {
                auto status = StatusDto::createShared();
                status->code = 500;
                status->status = "Internal Server Error";
                status->message = "Cannot establish connection to peripheral service.";
                response = createDtoResponse(Status::CODE_500, status);
            } else {
                response = createResponse(Status::CODE_200, std::to_string(result).c_str());
                response->putHeader(Header::CONTENT_TYPE, "application/json");
            }
        } else {
            auto status = StatusDto::createShared();
            status->code = 400;
            status->status = "Bad request";
            status->message = "Temperature out of range (-40c to +50c)";
            response = createDtoResponse(Status::CODE_400, status);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* TEMPERATURE_CONTROLLER_H */

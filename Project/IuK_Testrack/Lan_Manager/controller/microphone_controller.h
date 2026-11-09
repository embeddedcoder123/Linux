#ifndef MICROPHONE_CONTROLLER_H
#define MICROPHONE_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)


class MicrophoneController : public oatpp::web::server::api::ApiController {
public:
    MicrophoneController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<MicrophoneController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<MicrophoneController>(objectMapper);
    }

    ENDPOINT_INFO(getmicrophone) {
        info->summary = "Informs about device connected to audio input.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/microphone", getmicrophone) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.microphone_get();
        if(result.empty()) {
            auto status = StatusDto::createShared();
            status->status = "Internal Server Error";
            status->code = 500;
            status->message = "Cannot establish connection to peripherals service.";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200, result.c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }


 ENDPOINT_INFO(setmicrophone) {
        info->summary = "Set device connected to audio input.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/microphone", setmicrophone, BODY_STRING(oatpp::String, body)) {
        FLASHMODE();
        LOG("SET microphone: %s", body->c_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string str = body->std_str();

        // Validate input
        if (str.compare("\"No WAVE\"") == 0 || str.compare("\"WAVE\"") == 0) {
            std::string result = peripherals_service.microphone_update(str);
            if(result.empty()) {
                auto status = StatusDto::createShared();
                status->status = "Internal Server Error";
                status->code = 500;
                status->message = "Cannot establish connection to peripherals service.";
                response = createDtoResponse(Status::CODE_500, status);
            } else {
                response = createResponse(Status::CODE_200, result.c_str());
                response->putHeader(Header::CONTENT_TYPE, "application/json");
            }
        } else {
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 400;
            status->message = "Invalid json content. Content should be either No WAVE or WAVE (case-sensitive).";
            response = createDtoResponse(Status::CODE_400, status);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* MICROPHONE_CONTROLLER_H */

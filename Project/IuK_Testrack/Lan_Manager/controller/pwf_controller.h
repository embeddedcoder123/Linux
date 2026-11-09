#ifndef PWF_CONTROLLER_H
#define PWF_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)


class PwfController : public oatpp::web::server::api::ApiController {
public:
    PwfController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

    enum PWF {
        PAD             = 0x07,
        LIVING          = 0x05,
        DRIVING         = 0x0A,
        STANDSTILL      = 0x03,
        PARKING_OK      = 0x02,
        PARKING_NOK     = 0x01
    };

public:
    static std::shared_ptr<PwfController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<PwfController>(objectMapper);
    }

    ENDPOINT_INFO(getpwfcode) {
        info->summary = "Returns PWF raw code.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/getPwfCode", getpwfcode) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.pwfcode_get();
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

    ENDPOINT_INFO(getpwfmode) {
        info->summary = "Returns LED status of the PWF.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/getPwfMode", getpwfmode) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.pwfmode_get();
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

    ENDPOINT_INFO(setpwfmode) {
        info->summary = "Set new pwf code. The code depends on the specific customer device.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_400, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/setPwfMode", setpwfmode, BODY_STRING(oatpp::String, pwf)) {
        FLASHMODE();
        LOG("pwfcode=%s", pwf->c_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto status = StatusDto::createShared();
        try {
            uint8_t pwfcode = std::stoi(pwf->std_str());
            switch(pwfcode){
                case PWF::PAD:
                case PWF::LIVING:
                case PWF::STANDSTILL:
                case PWF::PARKING_OK:
                case PWF::PARKING_NOK:
                case PWF::DRIVING:
                    status = peripherals_service.pwfmode_set(pwfcode);
                    if (status->code == 200) {
                        response = createResponse(Status::CODE_200, pwf);
                        response->putHeader(Header::CONTENT_TYPE, "application/json");
                    } else {
                        response = createDtoResponse(Status(*(status->code), status->status->c_str()), status);
                    }
                    break;
                default:
                    status->status = "BAD REQUEST";
                    status->code = 400;
                    status->message = "Invalid input. PWF:" + pwf + " is not implemented.";
                    response = createDtoResponse(Status::CODE_400, status);
                    break;
            }
        } catch (...) {
            status->status = "BAD REQUEST";
            status->code = 400;
            status->message = "Invalid input. Please provide an integer.";
            response = createDtoResponse(Status::CODE_400, status);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* PWF_CONTROLLER_H */

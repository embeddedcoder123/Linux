#ifndef CLAMP_CONTROLLER_H
#define CLAMP_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

//#define LOG(...) OATPP_LOGD("CAN Controller: ", __VA_ARGS__)

class ClampController : public oatpp::web::server::api::ApiController {
public:
    ClampController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<ClampController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<ClampController>(objectMapper);
    }


    ENDPOINT_INFO(getclampmode) {
        info->summary = "Returns the clamp mode Manual or Auto.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/clampMode", getclampmode) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.clamp_mode_get();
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

    ENDPOINT_INFO(setclampmode) {
        info->summary = "Set the clamp mode to Manual or Auto. In manual mode the clamps can be set by the user, in Auto mode the clamps are controlled by the Auto. If Auto mode is set at least clamp 30 will be set to on, that Auto has supply. The new clampMode is returned.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/clampMode", setclampmode, BODY_STRING(oatpp::String, dto)) {
        FLASHMODE();
        LOG("SET clampmode: %s", dto->c_str())
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto status = peripherals_service.clamp_mode_update(dto->std_str());
        if(*(status->code) == 200) {
            response = createResponse(Status::CODE_200, status->status->c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        } else {
            response = createDtoResponse(Status(*(status->code), status->status->c_str()), status);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(getclampall) {
        info->summary = "Returns the state of clamp 30, 30b and 30f as well as the clampMode (compare API request clampMode)";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/clamps/all", getclampall) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.clamp_all_get();
        if(result.empty()) {
            auto status = StatusDto::createShared();
            status->code = 500;
            status->status = "Internal Server Error";
            status->message = "Cannot establish connection to peripheral service.";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200, result.c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }

   ENDPOINT_INFO(getclamp30) {
        info->summary = "Returns the state of clamp 30. Can be on (power supply connected) or off (no power supply connected)";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/clamps/30", getclamp30) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.clamp_30_get();
        if(result.empty()) {
            auto status = StatusDto::createShared();
            status->code = 500;
            status->status = "Internal Server Error";
            status->message = "Cannot establish connection to peripheral service.";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200, result.c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }

   ENDPOINT_INFO(getclamp30b) {
        info->summary = "Returns the state of clamp 30b. Can be on (power supply connected) or off (no power supply connected)";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/clamps/30b", getclamp30b) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.clamp_30b_get();
        if(result.empty()) {
            auto status = StatusDto::createShared();
            status->code = 500;
            status->status = "Internal Server Error";
            status->message = "Cannot establish connection to peripheral service.";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200, result.c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }

   ENDPOINT_INFO(getclamp30f) {
        info->summary = "Returns the state of clamp 30f. Can be on (power supply connected) or off (no power supply connected)";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/clamps/30f", getclamp30f) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.clamp_30f_get();
        if(result.empty()) {
            auto status = StatusDto::createShared();
            status->code = 500;
            status->status = "Internal Server Error";
            status->message = "Cannot establish connection to peripheral service.";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200, result.c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }


    ENDPOINT_INFO(putclamp30) {
        info->summary = "Returns the state of clamp 30. Can be on (power supply connected) or off (no power supply connected)";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/clamps/30", putclamp30, BODY_STRING(oatpp::String, body)) {
        FLASHMODE();
        LOG("clamp30", "body:%s", body->c_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.clamp_30_update(body->std_str());
        if(result.empty()) {
            auto status = StatusDto::createShared();
            status->code = 500;
            status->status = "Internal Server Error";
            status->message = "Cannot establish connection to peripheral service.";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200, result.c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(putclamp30b) {
        info->summary = "Returns the state of clamp 30b. Can be on (power supply connected) or off (no power supply connected)";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/clamps/30b", putclamp30b, BODY_STRING(oatpp::String, body)) {
        FLASHMODE();
        LOG("clamp30b", "body:%s", body->c_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(peripherals_service.is_manual_mode()) {
            std::string result = peripherals_service.clamp_30b_update(body->std_str());
            if(result.empty()) {
                auto status = StatusDto::createShared();
                status->code = 500;
                status->status = "Internal Server Error";
                status->message = "Cannot establish connection to peripheral service.";
                response = createDtoResponse(Status::CODE_500, status);
            } else {
                response = createResponse(Status::CODE_200, result.c_str());
                response->putHeader(Header::CONTENT_TYPE, "application/json");
            }
        } else {
            auto status = StatusDto::createShared();
            status->code = 400;
            status->status = "Bad request";
            status->message = "Not possible to change clamp 30b in auto mode!";
            response = createDtoResponse(Status::CODE_400, status);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(putclamp30f) {
        info->summary = "Returns the state of clamp 30b. Can be on (power supply connected) or off (no power supply connected)";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/clamps/30f", putclamp30f, BODY_STRING(oatpp::String, body)) {
        FLASHMODE();
        LOG("clamp30f", "body:%s", body->c_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(peripherals_service.is_manual_mode()) {
            std::string result = peripherals_service.clamp_30f_update(body->std_str());
            if(result.empty()) {
                auto status = StatusDto::createShared();
                status->code = 500;
                status->status = "Internal Server Error";
                status->message = "Cannot establish connection to peripheral service.";
                response = createDtoResponse(Status::CODE_500, status);
            } else {
                response = createResponse(Status::CODE_200, result.c_str());
                response->putHeader(Header::CONTENT_TYPE, "application/json");
            }
        } else {
            auto status = StatusDto::createShared();
            status->code = 400;
            status->status = "Bad request";
            status->message = "Not possible to change clamp 30f in auto mode!";
            response = createDtoResponse(Status::CODE_400, status);
        }
        CorsHeader::add(response);
        return response;
    }

};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* CLAMP_CONTROLLER_H */

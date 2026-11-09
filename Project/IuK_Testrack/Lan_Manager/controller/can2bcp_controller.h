#ifndef CAN2BCP_CONTROLLER_H
#define CAN2BCP_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)


class Can2bcpController : public oatpp::web::server::api::ApiController {
public:
    Can2bcpController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<Can2bcpController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<Can2bcpController>(objectMapper);
    }


    ENDPOINT_INFO(getcan2bcp) {
        info->summary = "Returns CAN to BCP connection status.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/CAN2BCP", getcan2bcp) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.can2bcp_get();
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

  ENDPOINT_INFO(putcan2bcp) {
        info->summary = "Set CAN to BCP connection status.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/CAN2BCP", putcan2bcp, BODY_STRING(oatpp::String, body)) {
        FLASHMODE();
        LOG("put can2bcp: %s", body->c_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string str = body->std_str();

        if (str.compare("\"open\"") == 0 || str.compare("\"close\"") == 0) {

            std::string result = peripherals_service.can2bcp_update(str);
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
            status->message = "Invalid json content. Content should be either open or close (case-sensitive).";
            response = createDtoResponse(Status::CODE_400, status);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* CAN2BCP_CONTROLLER_H */

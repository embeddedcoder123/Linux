#ifndef INTERNAL_ECALL_CONTROLLER_H
#define INTERNAL_ECALL_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"


#include OATPP_CODEGEN_BEGIN(ApiController)


class InternalecallController : public oatpp::web::server::api::ApiController {
public:
    InternalecallController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<InternalecallController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<InternalecallController>(objectMapper);
    }


    ENDPOINT_INFO(postinternalecallon) {
        info->summary = "Change state of internal eCall to connect.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/internalEcall/Connect", postinternalecallon) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.internalecall_on_post();
        if(204 == result->code) {
            return createResponse(Status::CODE_204, "");
        }else {
            return createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postinternalecalloff) {
        info->summary = "Change state of internal eCall to disconnect.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/internalEcall/Disconnect", postinternalecalloff) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.internalecall_off_post();
        if(204 == result->code) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(getinternalecallstatus) {
        info->summary = "Returns state of internal eCall.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/internalEcall/Status", getinternalecallstatus) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.internalecall_status_get();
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

};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* INTERNAL_ECALL_CONTROLLER_H */

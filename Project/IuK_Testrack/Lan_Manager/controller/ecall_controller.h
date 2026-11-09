#ifndef ECALL_CONTROLLER_H
#define ECALL_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

bool internalEcallConnected = false;

#include OATPP_CODEGEN_BEGIN(ApiController)


class EcallController : public oatpp::web::server::api::ApiController {
public:
    EcallController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<EcallController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<EcallController>(objectMapper);
    }


ENDPOINT_INFO(postecall) {
        info->summary = "Changes eCall pin state to high for 1s after this time state returns to low state.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_400, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/eCall", postecall, BODY_STRING(oatpp::String, body)) {
        FLASHMODE();
        LOG("POST ecall: %s", body->c_str())
        if (peripherals_service.internalecall_status_get() != "true"){
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 400;
            status->message = "Command ignored. Internal eCall Switch is disconnected.";
            auto response = createDtoResponse(Status::CODE_400, status);
            CorsHeader::add(response);
            return response;
        }
        auto result = peripherals_service.ecall_post(body->std_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(204 == *(result->code)) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* ECALL_CONTROLLER_H */

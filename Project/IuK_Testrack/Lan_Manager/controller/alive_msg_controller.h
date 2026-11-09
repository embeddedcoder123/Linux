#ifndef ALIVEMSG_CONTROLLER_H
#define ALIVEMSG_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)


class AlivemsgController : public oatpp::web::server::api::ApiController {
public:
    AlivemsgController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

    public:
    static std::shared_ptr<AlivemsgController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<AlivemsgController>(objectMapper);
    }

    ENDPOINT_INFO(postalivemsgon) {
        info->summary = "Starts sending cyclic crash signal.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/aliveMsg/On", postalivemsgon) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.alivemsg_on_post();
        if(204 == *(result->code)) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postalivemsgoff) {
        info->summary = "Stops sending cyclic crash signal.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/aliveMsg/Off", postalivemsgoff) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.alivemsg_off_post();
        if(204 == result->code) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }


    };

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* ALIVEMSG_CONTROLLER_H */

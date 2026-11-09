#ifndef AUTOECALL_CONTROLLER_H
#define AUTOECALL_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)


class AutoecallController : public oatpp::web::server::api::ApiController {
public:
    AutoecallController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

    public:
    static std::shared_ptr<AutoecallController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<AutoecallController>(objectMapper);
    }

    ENDPOINT_INFO(postautoecallon) {
        info->summary = "Starts sending cyclic eCall signal. If valid value is given then it is send, otherwise seved/default value is transmitted.";

        info->addResponse<Object<autoEcallDto>>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/autoEcall/On", postautoecallon, BODY_STRING(oatpp::String, payload)) {
        FLASHMODE();
        LOG("POST /api/autoEcall/On")

        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        oatpp::Object<StatusDto> result;

        if(payload && payload->std_str().size()){
            LOG("POST /api/autoEcall/On with payload")
            auto jsonObjectMapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
            auto dto = jsonObjectMapper->readFromString<oatpp::Object<autoEcallDto>>(payload);
            result = peripherals_service.autoecall_on_post(dto);
        } else {
            LOG("POST /api/autoEcall/On without payload")
            result = peripherals_service.autoecall_on_post();
        }

        if(204 == *(result->code)) {
            response = createResponse(Status::CODE_204, "");
        }else {
            response = createDtoResponse(Status::CODE_500, result);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postautoecalloff) {
        info->summary = "Stops sending cyclic eCall signal.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/autoEcall/Off", postautoecalloff) {
        FLASHMODE();
        auto result = peripherals_service.autoecall_off_post();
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

#endif /* AUTOECALL_CONTROLLER_H */

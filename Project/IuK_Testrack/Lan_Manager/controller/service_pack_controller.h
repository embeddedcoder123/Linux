#ifndef SERVICE_PACK_CONTROLLER_H
#define SERVICE_PACK_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"


#include OATPP_CODEGEN_BEGIN(ApiController)


class ServicepackController : public oatpp::web::server::api::ApiController {
public:
    ServicepackController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<ServicepackController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<ServicepackController>(objectMapper);
    }


   ENDPOINT_INFO(getsevicepack) {
        info->summary = "Returns information of Service Pack.";

        info->addResponse<oatpp::Object<ServicepackDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/servicepack", getsevicepack) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        oatpp::Object<ServicepackDto> result = peripherals_service.service_pack_get();
        if(result->status == nullptr) {
            auto errorStatus = StatusDto::createShared();
            errorStatus->status = "Internal server error";
            errorStatus->code = 500;
            errorStatus->message = "Cannot establish connection to Peripheral service.";
            response = createDtoResponse(Status::CODE_500, errorStatus);
        } else {
            response = createDtoResponse(Status::CODE_200,  result);
        }
        CorsHeader::add(response);
        return response;
    }


    };

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* SERVICE_PACK_CONTROLLER_H */

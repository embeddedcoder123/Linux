#ifndef STARTSTOP_CONTROLLER_H
#define STARTSTOP_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"


#include OATPP_CODEGEN_BEGIN(ApiController)


class StartstopController : public oatpp::web::server::api::ApiController {
public:
    StartstopController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<StartstopController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<StartstopController>(objectMapper);
    }


    ENDPOINT_INFO(poststartstop) {
        info->summary = "Resets all persisted information to default values.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/startStop", poststartstop) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.start_stop_post();
        if(204 == result->code) {
            response = createResponse(Status::CODE_204, "");
        }else {
            auto status = StatusDto::createShared();
            status->status = "Internal Server Error";
            status->code = 500;
            status->message = "Cannot establish connection to peripherals service.";
            response = createDtoResponse(Status::CODE_500, status);
        }
        CorsHeader::add(response);
        return response;
    }
};
    #include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* STARTSTOP_CONTROLLER_H */

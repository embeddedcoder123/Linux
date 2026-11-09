#ifndef ETHERNET_WAKEUP_CONTROLLER_H
#define ETHERNET_WAKEUP_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"


#include OATPP_CODEGEN_BEGIN(ApiController)


class EthernetwakeupController : public oatpp::web::server::api::ApiController {
public:
    EthernetwakeupController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<EthernetwakeupController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<EthernetwakeupController>(objectMapper);
    }


    ENDPOINT_INFO(postethernetwakeup) {
        info->summary = "Changes Ethernet WakeUp pin state to high for 500ms after this time state returns to low state.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/ethernet_WakeUp", postethernetwakeup) {
        FLASHMODE();
        auto result = peripherals_service.ethernet_wakeup_post();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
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

#endif /* ETHERNET_WAKEUP_CONTROLLER_H */

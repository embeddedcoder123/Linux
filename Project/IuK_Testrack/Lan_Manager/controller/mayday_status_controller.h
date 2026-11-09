#ifndef MAYDAY_STATUS_CONTROLLER_H
#define MAYDAY_STATUS_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"


#include OATPP_CODEGEN_BEGIN(ApiController)


class MaydaystatusController : public oatpp::web::server::api::ApiController {
public:
    MaydaystatusController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<MaydaystatusController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<MaydaystatusController>(objectMapper);
    }


   ENDPOINT_INFO(getmaydaystatus) {
        info->summary = "Returns current Mayday status.";

        info->addResponse<oatpp::Object<MaydaystatusDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/getMaydayStatus", getmaydaystatus) {
        FLASHMODE();
        auto response = createDtoResponse(Status::CODE_200,  peripherals_service.mayday_status_get());
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* MAYDAY_STATUS_CONTROLLER_H */

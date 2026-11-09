#ifndef FLASHMODE_CONTROLLER_H
#define FLASHMODE_CONTROLLER_H

#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class FlashmodeController : public oatpp::web::server::api::ApiController {
public:
    FlashmodeController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

public:
    static std::shared_ptr<FlashmodeController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<FlashmodeController>(objectMapper);
    }

    ENDPOINT_INFO(getFlashmode) {
        info->summary = "Returns whether flash mode is in progress.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/isFlashmodeOn", getFlashmode) {
        auto response = createResponse(Status::CODE_200, (FlashService::get_flashmode() ? "true" : "false"));
        response->putHeader(Header::CONTENT_TYPE, "application/json");
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postFlashmodeOn) {
        info->summary = "This method starts flash mode. During this mode functionality of rest Api is limited.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
    }

    ENDPOINT("POST", "/api/flashmodeOn", postFlashmodeOn) {
        FlashService::set_flashmode(true);
        auto response = createResponse(Status::CODE_204, "");
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postFlashmodeOff) {
        info->summary = "This method stops flash mode.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
    }

    ENDPOINT("POST", "/api/flashmodeOff", postFlashmodeOff) {
        FlashService::set_flashmode(false);
        auto response = createResponse(Status::CODE_204, "");
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* FLASHMODE_CONTROLLER_H */

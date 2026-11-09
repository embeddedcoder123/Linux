#ifndef IOS_ID_CONTROLLER_H
#define IOS_IDS_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

//#define LOG(...) OATPP_LOGD("IO Controller: ", __VA_ARGS__)


class IosidController : public oatpp::web::server::api::ApiController {
public:
    IosidController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<IosidController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<IosidController>(objectMapper);
    }


    ENDPOINT_INFO(getIOsid) {
        info->summary = "Value description";

        info->addResponse<Object<IosidDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/IOs/{idx}", getIOsid, PATH(oatpp::UInt8, idx)) {
        FLASHMODE();
        LOG("ios id: %d", *(idx.get()))
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        auto result = peripherals_service.ios_id_get(*(idx.get()));
        if(result->status) {
            response = createDtoResponse(Status::CODE_200, result);
        } else {
            auto status = StatusDto::createShared();
            status->status = "Internal Server Error";
            status->code = 500;
            status->message = "Cannot establish connection to peripherals service.";
            response = createDtoResponse(Status::CODE_500, status);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(putIOsid) {
        info->summary = "Value description";

        info->addConsumes<Object<IosidDto>>("application/json");

        info->addResponse<Object<IosidDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

      ENDPOINT("PUT", "/api/IOs/{id}", putIOsid,
              PATH(oatpp::UInt8, id),
              BODY_DTO(Object<StatusDto>, dto) ) {
        FLASHMODE();
        LOG("iosidController, id=%d, dto=%s", *(id.get()), dto->status->c_str());
        auto response = createDtoResponse(Status::CODE_200, peripherals_service.ios_id_update(*(id.get()), dto->status->std_str() == "high"));
        CorsHeader::add(response);
        return response;
    }

};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* IO_IDS_CONTROLLER_H */

#ifndef OBDETH_CONTROLLER_H
#define OBDETH_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"


#include OATPP_CODEGEN_BEGIN(ApiController)


class ObdethController : public oatpp::web::server::api::ApiController {
public:
    ObdethController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

public:
    static std::shared_ptr<ObdethController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<ObdethController>(objectMapper);
    }

    ENDPOINT_INFO(getobdethwakeup) {
        info->summary = "Returns OBD Eth WakeUp pin status.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/OBD_Eth_WakeUp", getobdethwakeup) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.obdeth_wakeup_get();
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

    ENDPOINT_INFO(putobdeth) {
        info->summary = "Returns OBD Eth WakeUp pin status.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/OBD_Eth_WakeUp", putobdeth, BODY_STRING(oatpp::String, dto)) {
        FLASHMODE();
        LOG("SET obdethwakeup: %s", dto->c_str())
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
	    std::string cm_type = dto->std_str();
    	if (cm_type.compare("\"high\"") == 0 || cm_type.compare("\"low\"") == 0) {
            std::string result = peripherals_service.obdeth_update(cm_type);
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
    	} else {
        	auto status = StatusDto::createShared();
        	status->status = "ERROR";
        	status->code = 400;
        	status->message = "Invalid json content. Valid values are high or low (case-sensitive)";
        	response = createDtoResponse(Status::CODE_400, status);
    	}
        CorsHeader::add(response);
        return response;
    }

 };

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* OBDETH_CONTROLLER_H */

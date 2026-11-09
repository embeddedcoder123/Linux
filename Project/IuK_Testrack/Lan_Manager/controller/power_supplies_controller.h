#ifndef POWER_SUPPLIES_CONTROLLER_H
#define POWER_SUPPLIES_CONTROLLER_H

#include "../service/power_manager_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

class powersuppliesController : public oatpp::web::server::api::ApiController {
public:
    powersuppliesController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PowerManagerService power_manager_service;

public:
    static std::shared_ptr<powersuppliesController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<powersuppliesController>(objectMapper);
    }

    ENDPOINT_INFO(powerSupplies) {
        info->summary = "Returns information of the connected power supplies such as name, measured voltage and measured current as a list of the built-in power supplies. The standard power supply, which is always buil -in the test rack, is called fix. As separate options, up to two additional power supplies canbeintegrated. On the one hand, a separated power supply for separation of the measurement devices, called mes, on the other hand a variable power supply, called var, for which the voltage can be controlled from the GUI and API. Finally, an external power supply ext can be connected to the respective connectors at the test rack (compare manual instructions).";

        info->addResponse<oatpp::List<oatpp::Object<PowerSuppliesDto>>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/powerSupplies", powerSupplies) {
        FLASHMODE();
        auto response = createDtoResponse(Status::CODE_200, power_manager_service.power_supplies_get());
        CorsHeader::add(response);
        return response;
    }


    ENDPOINT_INFO(putpowerSupplies) {
        info->summary = "Set voltage of the variable power supply. Only available if power supply can be controllable - isControllable attribute is true.";

       // info->addConsumes<oatpp::List<oatpp::Object<PowerSuppliesDto>>>("application/json");

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/powerSupplies/{powerSupplyId}", putpowerSupplies,
			PATH(oatpp::Int32, powerSupplyId),
			BODY_STRING(oatpp::String, dto))
    {
        FLASHMODE();
        OATPP_LOGD("powersuppliesController", "powerSupplyId=%d, dto=%s", *(powerSupplyId.get()), dto->c_str());
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        uint16_t voltage = std::stoi(dto->std_str());
        auto result = power_manager_service.power_supplies_update(*(powerSupplyId.get()), voltage);
        if(*(result->code) == 204) {
            response = createResponse(Status::CODE_204, "");
        } else {
            response = createDtoResponse(Status(*(result->code), result->status->c_str()), result);
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* POWER_SUPPLIES_CONTROLLER_H */

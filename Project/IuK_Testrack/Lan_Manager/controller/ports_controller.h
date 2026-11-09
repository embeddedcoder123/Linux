#ifndef PORTS_CONTROLLER_H
#define PORTS_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/power_manager_service.h"

#include "../../include/json/json.hpp"
#include "../../Peripherals/testbench_controller.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/web/server/interceptor/ResponseInterceptor.hpp"

#include <regex>

#include OATPP_CODEGEN_BEGIN(ApiController)

using json = nlohmann::json;

class PortsController : public oatpp::web::server::api::ApiController {
public:
    PortsController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;
    PowerManagerService power_manager_service;

    template<typename T>
    T get_json_value(json object, std::string key, T def) {
        try {
            def = object.value<T>(key, def);
        }catch(std::exception &e){
            LOG("get value from json exception: %s", e.what())
        }
        return def;
    }

    bool request_validate_ports(const std::string body, std::string& error_message, json port)
    {
        try {
            auto data = json::parse(body);
            for (const auto &item : data.items()) {
                if (item.key() == testbench_controller::pin::PS_ID) {
                    if ((item.value().type() != json::value_t::number_integer)
                            && (item.value().type() != json::value_t::number_unsigned)) {
                        error_message = "Power supply id is out of range. Valid values: -1 (OFF), 0 (FIX), 1 (VAR), 3 (EXT)" + item.key();
                        return false;
                    }
                    int value = item.value();
                    if (!power_manager_service.is_powersupply_available(value)) {
                        error_message = "Power supply with this id is unavailable: " + to_string(value);
                        return false;
                    }
                    if ((value > 0) && !get_json_value(port, "sourceSelectable", false)) {
                        error_message = "Invalid power supply id. This port only accepts values: -1 (OFF) and 0 (ON)";
                        return false;
                    }
                } else if (item.key() == testbench_controller::pin::DEVICE_NAME) {
                    if (item.value().type() != json::value_t::string) {
                            error_message = "Invalid type for DEVICE_NAME: requires a string.";
                            return false;
                    }
                } else if (item.key() == testbench_controller::pin::EFUSE) {
                    regex reg("[0-9a-fA-F]{15}");  // Assuming EFUSE code must be exactly 16 hex characters.
                    if (item.value().type() != json::value_t::string) {
                            error_message = "Invalid type for EFUSE: requires a string.";
                            return false;
                    }
                    string efuse = item.value().get<std::string>();
                    if (!regex_match(efuse, reg) && !efuse.empty()) {
                            error_message = "EFUSE value does not match required format (16 hex characters) or is not empty: " + item.value().get<std::string>();
                            return false;
                    }
                    if(!get_json_value(port, testbench_controller::pin::EFUSE_EDITABLE, false)){
                            error_message = "eFuse is not editable.";
                            return false;
                    }
                } else if (item.key() == testbench_controller::pin::UMESS_STATUS) {
                    if (item.value().type() != json::value_t::boolean) {
                            error_message = "Invalid type for UMESS_STATUS: requires a boolean.";
                            return false;
                    }
                    if(!get_json_value(port, testbench_controller::pin::UMESS_AVAILABLE, false)){
                            error_message = "uMess is unavailable.";
                            return false;
                    }
                } else if(item.key() == testbench_controller::pin::CLAMP_SELECTION) {
                    if (item.value().type() != json::value_t::string) {
                        error_message = "Invalid type for CLAMP_SELECTION: requires a string.";
                        return false;
                    }else if (!((string(item.value()) == "30") ||(string(item.value()) == "30b"))) {
                        error_message = "Invalid value of CLAMP_SELECTION: requires \"30\" or \"30b\".";
                        return false;
                    }
                    if(!get_json_value(port, testbench_controller::pin::CLAMP_SELECTION_AVAILABLE, false)){
                        error_message = "CLAMP_SELECTION is unavailable.";
                        return false;
                    }
                } else {
                        error_message = "Unexpected item key: " + item.key() + "\n";
                        return false;  // Unknown or unsupported key
                }
            }
        } catch (const exception &e) {
            error_message = "Exception encountered while validating update content: " + string(e.what());
            return false;
        }
        //error_message = "All items are valid.";
        return true;  // All checks passed
    }

public:
    static std::shared_ptr<PortsController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<PortsController>(objectMapper);
    }

    ENDPOINT_INFO(getports) {
      info->summary = "Returns information of the ECU ports and connectors at the test rack.";

      info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/ports", getports) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.ports_get();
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

    ENDPOINT_INFO(getportsid) {
        info->summary = "Returns information of the selected port. Port`s values.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
    }

    ENDPOINT("GET", "/api/ports/{portId}", getportsid, PATH(oatpp::Int16, portId)) {
        FLASHMODE();
        //OATPP_LOGD("portsController", "portId=%d", *(portId.get()));
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string port_str = peripherals_service.portid_get(*portId.get()).c_str();
        if(port_str.size() > 0) {
            response = createResponse(Status::CODE_200, peripherals_service.portid_get(*portId.get()).c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        } else {
            auto status = StatusDto::createShared();
            status->code = 404;
            status->status = "Not found";
            status->message = "Cannot find such port!";
            response = createDtoResponse(Status::CODE_404, status);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(putportid) {
      info->summary = "Allows to set specific port properties.";

      //info->addResponse<Object<PortsDto>>(Status::CODE_200, "application/json");
      info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/ports/{portId}", putportid, PATH(oatpp::Int16, portId), BODY_STRING(oatpp::String, body)) {
        FLASHMODE();
        LOG("PUT port %d : %s", *(portId.get()), body->c_str())
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string port_str = peripherals_service.portid_get(*(portId.get()));
        json port_json;
        std::string error_message;
        try {
            port_json = json::parse(port_str);
        } catch(const exception &e) {
            LOG("PUT port : Invalid port content from service: %s", e.what())
        }
        if(port_str.empty()) {
            auto status = StatusDto::createShared();
            status->code = 404;
            status->status = "Not found";
            status->message = "Cannot find such port!";
            response = createDtoResponse(Status::CODE_404, status);
        } else if(!request_validate_ports(body->std_str(), error_message, port_json)) {
            auto status = StatusDto::createShared();
            status->code = 400;
            status->status = "Bad request";
            status->message = error_message.c_str();
            response = createDtoResponse(Status::CODE_400, status);
        } else {
            std::string payload = peripherals_service.portid_update(*(portId.get()), body->std_str());
            if(payload.empty()) {
                auto status = StatusDto::createShared();
                status->code = 500;
                status->status = "Internal Server Error";
                status->message = "Cannot establish connection to peripheral service.";
                response = createDtoResponse(Status::CODE_500, status);
            } else {
                response = createResponse(Status::CODE_200, payload.c_str());
                response->putHeader(Header::CONTENT_TYPE, "application/json");
            }
        }
        CorsHeader::add(response);
        return response;
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* PORTS_CONTROLLER_H */

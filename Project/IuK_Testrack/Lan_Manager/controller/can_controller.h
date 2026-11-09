#ifndef CAN_CONTROLLER_H
#define CAN_CONTROLLER_H

#include "../service/peripherals_service.h"
#include "../service/flash_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/utils/ConversionUtils.hpp"

#include OATPP_CODEGEN_BEGIN(ApiController)

//#define LOG(...) OATPP_LOGD(__FILE__, __VA_ARGS__)

class CanController : public oatpp::web::server::api::ApiController {
public:
    CanController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    PeripheralsService peripherals_service;

    std::string valid_put_msg_cyclictime(Object<CanMessageDto> dto) {
        return (!dto->cyclic || ((dto->cycletime == 50) || (dto->cycletime == 100) || (dto->cycletime == 200))) ? "" : "Invalid \"cyclictime\" value!";
    }

    std::string valid_put_msg_msg_id(Object<CanMessageDto> dto) {
        return ((dto->msg_id != nullptr)
                && (dto->msg_id->std_str().find_first_not_of("0123456789abcdefABCDEF") == std::string::npos)) ? "" : "Invalid \"msg_id\" value!";
    }

    std::string valid_put_msg_data(Object<CanMessageDto> dto) {
        return ((dto->data != nullptr) && (dto->data->std_str().find_first_not_of("0123456789abcdefABCDEF") == std::string::npos)) ? "" : "Invalid \"data\" value!";
    }

    std::string valid_put_msg_cyclic(Object<CanMessageDto> dto) {
        return (dto->cyclic != nullptr) ? "" : "Invalid \"cyclic\" value!";
    }

    std::string valid_put_msg_isRunning(Object<CanMessageDto> dto) {
        return (dto->isRunning != nullptr) ? "" : "Invalid \"isRunning\" value!";
    }

    std::string valid_put_msg_name(Object<CanMessageDto> dto) {
        return (dto->name != nullptr) ? "" : "Invalid \"name\" value!";
    }

    bool valid_put_msg(std::string &result, Object<CanMessageDto> dto) {
        result = valid_put_msg_cyclic(dto);
        if (result.empty()) result = valid_put_msg_cyclictime(dto);
        if (result.empty()) result = valid_put_msg_data(dto);
        if (result.empty()) result = valid_put_msg_isRunning(dto);
        if (result.empty()) result = valid_put_msg_msg_id(dto);
        if (result.empty()) result = valid_put_msg_name(dto);
        return result.empty();
    }

    void trim_str(std::string & str) {
        // trim trailing spaces
        size_t endpos = str.find_last_not_of(" \t\n\r");
        size_t startpos = str.find_first_not_of(" \t\n\r");
        if( std::string::npos != endpos )
        {
            str = str.substr( 0, endpos+1 );
            str = str.substr( startpos );
        } else {
            str.erase(std::remove(std::begin(str), std::end(str), ' '), std::end(str));
        }
        str.erase(std::remove(std::begin(str), std::end(str), '\"'), std::end(str));
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> get_can_name(uint8_t id){
        LOG("GET name of the CAN bus with id: CAN%d", id)
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.get_can_name(id);
        if(result.empty()){
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 500;
            status->message = "Cannot fetch data from peripherals service!";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200, ("\""+result+"\"").c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> set_can_name(uint8_t id, std::string name){
        LOG("SET name: %s, of the CAN bus with id: CAN%d", name.c_str(), id)
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result = peripherals_service.get_can_name(id);
        trim_str(name);
        if(!peripherals_service.set_can_name(id, name)){
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 500;
            status->message = "Cannot fetch data from peripherals service!";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_200,  ("\""+name+"\"").c_str());
            response->putHeader(Header::CONTENT_TYPE, "application/json");
        }
        CorsHeader::add(response);
        return response;
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> start_can_msg(uint8_t id, uint16_t idx){
        LOG("Start can message with id %d, of the CAN bus with id: CAN%d", idx, id)
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(!peripherals_service.start_can_msg(id, idx)){
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 423;
            status->message = "Can't start the sending of the message!";
            response = createDtoResponse(Status::CODE_423, status);
        } else {
            response = createResponse(Status::CODE_204,  "");
        }
        CorsHeader::add(response);
        return response;
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> stop_can_msg(uint8_t id, uint16_t idx){
        LOG("Stop can message with id %d, of the CAN bus with id: CAN%d", idx, id)
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(!peripherals_service.stop_can_msg(id, idx)){
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 500;
            status->message = "Can't stop the sending of the message!";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_204,  "");
        }
        CorsHeader::add(response);
        return response;
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> delete_can_msg(uint8_t id, uint16_t idx){
        LOG("Delete can message with id %d, of the CAN bus with id: CAN%d", idx, id)
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(!peripherals_service.delete_can_msg(id, idx)){
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 500;
            status->message = "Can't delete the message!";
            response = createDtoResponse(Status::CODE_500, status);
        } else {
            response = createResponse(Status::CODE_204,  "");
        }
        CorsHeader::add(response);
        return response;
    }

public:
    static std::shared_ptr<CanController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<CanController>(objectMapper);
    }

    ENDPOINT_INFO(getName0) {
        info->summary = "Returns name of CAN bus assigned to specified CAN_ID";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/CAN0", getName0) {
        FLASHMODE();
        return get_can_name(0);
    }


    ENDPOINT_INFO(getName1) {
        info->summary = "Returns name of CAN bus assigned to specified CAN_ID";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/CAN1", getName1) {
        FLASHMODE();
        return get_can_name(1);
    }

    ENDPOINT_INFO(getName2) {
        info->summary = "Returns name of CAN bus assigned to specified CAN_ID";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/CAN2", getName2) {
        FLASHMODE();
        return get_can_name(2);
    }

    ENDPOINT_INFO(getName3) {
        info->summary = "Returns name of CAN bus assigned to specified CAN_ID";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/CAN3", getName3) {
        FLASHMODE();
        return get_can_name(3);
    }

    ENDPOINT_INFO(setName0) {
        info->summary = "Assignes name of the CAN0 bus. This value will be persisted.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/CAN0", setName0, BODY_STRING(oatpp::String, dto)) {
        FLASHMODE();
        return set_can_name(0, dto->std_str());
    }

    ENDPOINT_INFO(setName1) {
        info->summary = "Assignes name of the CAN1 bus. This value will be persisted.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/CAN1", setName1, BODY_STRING(oatpp::String, dto)) {
        FLASHMODE();
        return set_can_name(1, dto->std_str());
    }

    ENDPOINT_INFO(setName2) {
        info->summary = "Assignes name of the CAN2 bus. This value will be persisted.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/CAN2", setName2, BODY_STRING(oatpp::String, dto)) {
        FLASHMODE();
        return set_can_name(2, dto->std_str());
    }

    ENDPOINT_INFO(setName3) {
        info->summary = "Assignes name of the CAN3 bus. This value will be persisted.";

        info->addResponse<oatpp::String>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/CAN3", setName3, BODY_STRING(oatpp::String, dto)) {
        FLASHMODE();
        return set_can_name(3, dto->std_str());
    }

    ENDPOINT_INFO(getMsgList) {
        info->summary = "Returns list of messages prepared for this CAN bus.";

        info->addResponse<oatpp::List<oatpp::Object<CanMessageDto>>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/{canId}/Messages", getMsgList, PATH(oatpp::String, canId)) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(canId->std_str() == "CAN0"){
            response = createDtoResponse(Status::CODE_200, peripherals_service.get_can_message_list(0));
        } else if (canId->std_str() == "CAN1") {
            response = createDtoResponse(Status::CODE_200, peripherals_service.get_can_message_list(1));
        } else if (canId->std_str() == "CAN2") {
            response = createDtoResponse(Status::CODE_200, peripherals_service.get_can_message_list(2));
        } else if (canId->std_str() == "CAN3") {
            response = createDtoResponse(Status::CODE_200, peripherals_service.get_can_message_list(3));
        } else {
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 404;
            status->message = std::string("Cannot find resource with "+canId->std_str()+" id!").c_str();
            response = createDtoResponse(Status::CODE_404, status);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(getMsg) {
        info->summary = "Returns CAN message with specific identifier.";

        info->addResponse<oatpp::Object<CanMessageDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/{canId}/Messages/{msgId}", getMsg, PATH(oatpp::String, canId), PATH(oatpp::UInt32, msgId)) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        oatpp::Object<CanMessageDto> result;
        if(canId->std_str() == "CAN0"){
            result = peripherals_service.get_can_message(0, *(msgId.get()));
        } else if (canId->std_str() == "CAN1") {
            result = peripherals_service.get_can_message(1, *(msgId.get()));
        } else if (canId->std_str() == "CAN2") {
            result = peripherals_service.get_can_message(2, *(msgId.get()));
        } else if (canId->std_str() == "CAN3") {
            result = peripherals_service.get_can_message(3, *(msgId.get()));
        } else {
            auto status = StatusDto::createShared();
            status->status = "Not found";
            status->code = 404;
            status->message = std::string("Cannot find resource with "+canId->std_str()+" id!").c_str();
            response = createDtoResponse(Status::CODE_404, status);
        }
        if(result) {
            response = createDtoResponse(Status::CODE_200, result);
        } else {
            auto status = StatusDto::createShared();
            status->status = "Not found";
            status->code = 404;
            status->message = std::string("Cannot find message with id "+(oatpp::utils::conversion::int32ToStr(msgId))->std_str()+" on CAN bus "+canId->std_str()+" !").c_str();
            response = createDtoResponse(Status::CODE_404, status);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(setMsg) {
        info->summary = "Create new or update existing CAN message.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_423, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("PUT", "/api/{canId}/Messages/{msgId}", setMsg,
                PATH(oatpp::String, canId),
                PATH(oatpp::UInt32, msgId),
                BODY_DTO(Object<CanMessageDto>, dto)) {
        FLASHMODE();
        auto jsonObjectMapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
        oatpp::String json = jsonObjectMapper->writeToString(dto);
        LOG("SET msg: %s, of the CAN bus with id: %s, msg id: %d", json->c_str(), canId->c_str(), *(msgId.get()))
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        std::string result;
        std::string remarks = "";
        dto->index_no = msgId;
        auto status = StatusDto::createShared();

        if(!valid_put_msg(remarks, dto)) {    
            status->status = "Bad request";
            status->code = 400;
            status->message = remarks.c_str();
            response = createDtoResponse(Status::CODE_400, status);
        } else {
            if(canId->std_str() == "CAN0"){
                status = peripherals_service.set_can_message(0, dto);
            } else if (canId->std_str() == "CAN1") {
                status = peripherals_service.set_can_message(1, dto);
            } else if (canId->std_str() == "CAN2") {
                status = peripherals_service.set_can_message(2, dto);
            } else if (canId->std_str() == "CAN3") {
                status = peripherals_service.set_can_message(3, dto);
            } else {
                status->status = "Not found";
                status->code = 404;
                status->message = std::string("Cannot find resource with "+canId->std_str()+" id!").c_str();
                response = createDtoResponse(Status::CODE_404, status);
            }
            response = createDtoResponse(Status(*(status->code), status->status->c_str()), status);
        }
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postStart) {
        info->summary = "Start sending cyclic message or send message once if this is not cyclic.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_423, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/{canId}/Messages/{msgId}/Start", postStart,
                PATH(oatpp::String, canId),
                PATH(oatpp::UInt16, msgId)) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(canId->std_str() == "CAN0"){
            response = start_can_msg(0, *(msgId.get()));
        } else if (canId->std_str() == "CAN1") {
            response = start_can_msg(1, *(msgId.get()));
        } else if (canId->std_str() == "CAN2") {
            response = start_can_msg(2, *(msgId.get()));
        } else if (canId->std_str() == "CAN3") {
            response = start_can_msg(3, *(msgId.get()));
        } else {
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 404;
            status->message = std::string("Cannot find resource with "+canId->std_str()+" id!").c_str();
            response = createDtoResponse(Status::CODE_404, status);
        }

        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postStop) {
        info->summary = "Stop sending cyclic message.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/{canId}/Messages/{msgId}/Stop", postStop,
                PATH(oatpp::String, canId),
                PATH(oatpp::UInt16, msgId)) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(canId->std_str() == "CAN0"){
            response = stop_can_msg(0, *(msgId.get()));
        } else if (canId->std_str() == "CAN1") {
            response = stop_can_msg(1, *(msgId.get()));
        } else if (canId->std_str() == "CAN2") {
            response = stop_can_msg(2, *(msgId.get()));
        } else if (canId->std_str() == "CAN3") {
            response = stop_can_msg(3, *(msgId.get()));
        } else {
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 404;
            status->message = std::string("Cannot find resource with "+canId->std_str()+" id!").c_str();
            response = createDtoResponse(Status::CODE_404, status);
        }

        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(postDelete) {
        info->summary = "Deletes the message from list of this CAN bus.";

        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("POST", "/api/{canId}/Messages/{msgId}/Delete", postDelete,
                PATH(oatpp::String, canId),
                PATH(oatpp::UInt16, msgId)) {
        FLASHMODE();
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
        if(canId->std_str() == "CAN0"){
            response = delete_can_msg(0, *(msgId.get()));
        } else if (canId->std_str() == "CAN1") {
            response = delete_can_msg(1, *(msgId.get()));
        } else if (canId->std_str() == "CAN2") {
            response = delete_can_msg(2, *(msgId.get()));
        } else if (canId->std_str() == "CAN3") {
            response = delete_can_msg(3, *(msgId.get()));
        } else {
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 404;
            status->message = std::string("Cannot find resource with "+canId->std_str()+" id!").c_str();
            response = createDtoResponse(Status::CODE_404, status);
        }

        CorsHeader::add(response);
        return response;
    }

};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* CAN_CONTROLLER_H */

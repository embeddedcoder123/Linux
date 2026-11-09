#include "peripherals_service.h"
#include "../../include/json/json.hpp"
#include "../../Peripherals/gen-cpp/peripherals_types.h"
#include "../../common/peripherals_driver.h"
#include <iostream>
#include <sstream>
#include "oatpp/core/macro/codegen.hpp"

#define LOG(...) OATPP_LOGD("Peripherals Service: ", __VA_ARGS__)

#define IO_EXPANDER_0 0
#define IO_EXPANDER_1 1

using json = nlohmann::json;

PeripheralsService::PeripheralsService(){}

std::string PeripheralsService::get_can_name(uint8_t id){
    std::string result = "";

    try {
        PeriheralsDriver driver;
        driver.get().get_can_name(result, (peripherals::CAN_Device::type)id);
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return result;
}

bool PeripheralsService::set_can_name(uint8_t id, std::string name){
    bool result = false;
    try {
        PeriheralsDriver driver;
        driver.get().set_can_name((peripherals::CAN_Device::type)id, name);
        result = true;
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return result;
}

oatpp::List<oatpp::Object<CanMessageDto>> PeripheralsService::get_can_message_list(uint8_t id) {
    auto res_list = oatpp::List<oatpp::Object<CanMessageDto>>::createShared();
    try {
        std::vector<peripherals::CAN_Message> msg_vector;
        PeriheralsDriver driver;
        driver.get().get_can_messages(msg_vector, (peripherals::CAN_Device::type)id);
        for (const auto &elem : msg_vector) {
            auto msg = CanMessageDto::createShared();
            msg->index_no = elem.index_no;
            msg->name = elem.name.c_str();
            std::stringstream str_s;
            str_s << std::hex << elem.msg_id;
            msg->msg_id = str_s.str().c_str();
            msg->data = elem.data.c_str();
            msg->cyclic = elem.cyclic;
            msg->cycletime = elem.cycletime_ms;
            msg->isRunning = elem.is_running;
            res_list->push_back(msg);
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res_list;
}

oatpp::Object<CanMessageDto> PeripheralsService::get_can_message(uint8_t id, uint16_t msg_idx) {
    auto msg = CanMessageDto::createShared();
    try {
        peripherals::CAN_Message res;
        PeriheralsDriver driver;
        driver.get().get_can_message(res, (peripherals::CAN_Device::type)id, msg_idx);
        msg->index_no = res.index_no;
        msg->name = res.name.c_str();
        std::stringstream str_s;
        str_s << std::hex << res.msg_id;
        msg->msg_id = str_s.str().c_str();
        msg->data = res.data.c_str();
        msg->cyclic = res.cyclic;
        msg->cycletime = res.cycletime_ms;
        msg->isRunning = res.is_running;
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return msg;
}

oatpp::Object<StatusDto> PeripheralsService::set_can_message(uint8_t id, oatpp::Object<CanMessageDto> msg) {
    std::string result = "";
    auto status = StatusDto::createShared();
    try {
        peripherals::CAN_Message msg_to_set;
        msg_to_set.index_no = msg->index_no;
        msg_to_set.name = msg->name->std_str();
        unsigned int msg_id;
        std::stringstream str_s;
        str_s << std::hex << msg->msg_id->std_str();
        str_s >> msg_id;
        msg_to_set.msg_id = msg_id;
        msg_to_set.data = msg->data->std_str();
        msg_to_set.cyclic = msg->cyclic;
        msg_to_set.cycletime_ms = msg->cycletime;
        msg_to_set.is_running = msg->isRunning;
        PeriheralsDriver driver;
        driver.get().set_can_message(result, (peripherals::CAN_Device::type)id, msg_to_set);
        if(result.empty()){
            status->status = "";
            status->code = 204;
            status->message = "";
        } else {
            status->status = "Bad request";
            status->code = 400;
            status->message = result.c_str();
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to peripheral service!";
    }
    return status;
}

bool PeripheralsService::start_can_msg(uint8_t id, uint16_t idx) {
    bool result = false;
    try {
        PeriheralsDriver driver;
        result = driver.get().start_cyclic_sending((peripherals::CAN_Device::type)id, idx);
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return result;
}

bool PeripheralsService::stop_can_msg(uint8_t id, uint16_t idx) {
    bool result = true;
    try {
        PeriheralsDriver driver;
        driver.get().stop_cyclic_sending((peripherals::CAN_Device::type)id, idx);
    } catch (...) {
        result = false;
        LOG("Cannot establish connection to peripheral service!")
    }
    return result;
}

bool PeripheralsService::delete_can_msg(uint8_t id, uint16_t idx) {
    bool result = true;
    try {
        PeriheralsDriver driver;
        driver.get().delete_can_message((peripherals::CAN_Device::type)id, idx);
    } catch (...) {
        result = false;
        LOG("Cannot establish connection to peripheral service!")
    }
    return result;
}


std::string PeripheralsService::ios_get() {
    std::string ios = "[]";
    try {
        PeriheralsDriver driver;
        driver.get().get_all_io_states(ios);
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return ios;
}


std::string PeripheralsService::flaps_get() {
    std::string result;
    try {
        PeriheralsDriver driver;
        driver.get().get_flaps(result);
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return result;
}

bool PeripheralsService::flaps_update(const std::string payload, std::string &status) {
    bool result = true;
    try {
        PeriheralsDriver driver;
        driver.get().set_flaps(status, payload);
    } catch (...) {
        result = false;
        LOG("Cannot establish connection to peripheral service!");
    }
    return result;
}

std::int32_t PeripheralsService::temperature_get() {
    std::int32_t temp = 255;
    try {
        PeriheralsDriver driver;
        temp = driver.get().get_temperature();
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!");
    }
    return temp;
}

std::int32_t PeripheralsService::temperature_update(int32_t temp){
    int32_t result = 255;
    try {
        if (temp >= -40 && temp <= 50) {
            PeriheralsDriver driver;
            driver.get().set_temperature(temp);
            result = temp;
        } else {
          LOG("Temperature out of range (-40c to +50c)");
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!");
    }
    return result;
}


std::string PeripheralsService::get_efuse(){
    std::string hexdeci;
    try {
        std::string port_str;
        PeriheralsDriver driver;
        driver.get().get_port(port_str, 512); // 512 is IPB id
	json elem = json::parse(port_str);
        hexdeci = "\"" + elem.value<std::string>("eFuse", "") + "\"";
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return hexdeci;
}

std::string PeripheralsService::pwfcode_get() {
    std::string result;
    try {
        PeriheralsDriver driver;
        driver.get().get_pwf_code(result);
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!");
    }
    return result;
}


std::string PeripheralsService::pwfmode_get(){
    std::string result;
    try {
        PeriheralsDriver driver;
        driver.get().get_pwf(result);
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!");
    }
    return result;
}


oatpp::Object<StatusDto> PeripheralsService::pwfmode_set(const uint8_t pwfcode){
    auto status = StatusDto::createShared();
    try {
        if (pwfcode > 15) {
            status->status = "Bad request";
            status->code = 400;
            status->message = "PWF code validation, this value must be unsigned and cannot be greater than 15 (value range on 4 bits)!";
        } else {
            PeriheralsDriver driver;
            driver.get().set_pwf(pwfcode);
            status->code = 200;
            status->message = "OK";
        }
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to periperials service!";
    }
    return status;
}


oatpp::Object<StatusDto> PeripheralsService::alivemsg_on_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().start_alive_msg();;
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to System Monitor service!";
    }
    return status;
}

oatpp::Object<StatusDto> PeripheralsService::alivemsg_off_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().stop_alive_msg();
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to System Monitor service!";
    }
    return status;
}


oatpp::Object<ServicepackDto> PeripheralsService::service_pack_get(){
    auto pack = oatpp::Object<ServicepackDto>::createShared();
    try {
        PeriheralsDriver driver;
        if(driver.get().is_sp25()) {
            pack->status = "SP25";
        } else if(driver.get().is_ruko()) {
            pack->status = "EES25-R";
        } else {
            pack->status = "SP21";
        }
    }  catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return pack;
}

bool validate_crash_signal(const std::string crash_signal){
    return all_of(crash_signal.begin(), crash_signal.end(), ::isxdigit);
}

oatpp::Object<StatusDto> PeripheralsService::autoecall_on_post(const oatpp::Object<autoEcallDto> dto){
    auto status = StatusDto::createShared();
    try {
        std::string crash_signal = dto->crashSignal->c_str();
        crash_signal.erase(crash_signal.find_last_not_of("\n\r")+1);
        bool isValidCode = std::all_of(crash_signal.begin(), crash_signal.end(), [](unsigned char ch) {
                            return std::isxdigit(ch);
                            });
        PeriheralsDriver driver;
        if(isValidCode || crash_signal.empty() || crash_signal == "---"){
            driver.get().start_cycle_with_signal(crash_signal);
            status->code = 204;
        }
        else{
            status->status = "Invalid Value";
            status->code = 500;
            status->message = "Recieved invalid crash signal value.";
        }
            
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to System Monitor service!";
    }
    return status;
}

oatpp::Object<StatusDto> PeripheralsService::autoecall_on_post() {
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().start_auto_ecall();
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to peripheral service!";
    }
    return status;
}

oatpp::Object<StatusDto> PeripheralsService::autoecall_off_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().stop_auto_ecall();
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to peripheral service!";
    }
    return status;
}

oatpp::Object<StatusDto> PeripheralsService::usersetting_save_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().save_settings();
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to peripheral service!";
    }
    return status;
}

oatpp::Object<StatusDto> PeripheralsService::usersetting_apply_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().load_settings();
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to peripheral service!";
    }
    return status;
}

oatpp::Object<StatusDto> PeripheralsService::usersetting_reset_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().reset_settings();
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to peripheral service!";
    }
    return status;
}

std::string PeripheralsService::clamp_mode_get(){
    std::string res = "";
    try {
        PeriheralsDriver driver;
        peripherals::ClampMode::type clampMode = driver.get().get_clamp_mode();
        switch (clampMode) {
            case peripherals::ClampMode::BCP:
                res = "\"Auto\"";
                break;
            case peripherals::ClampMode::MANUAL:
                res = "\"Manual\"";
                break;
            default:
                return "Received unmapped clamp mode.";
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;
}

bool PeripheralsService::is_manual_mode() {
    bool res = false;
    try {
        PeriheralsDriver driver;
        res = driver.get().get_clamp_mode() == peripherals::ClampMode::MANUAL;
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;
}

oatpp::Object<StatusDto> PeripheralsService::clamp_mode_update(const std::string dto){
    auto status = StatusDto::createShared();
    peripherals::ClampMode::type cm;
    status->code = 200;
    status->status = dto.c_str();
    if (dto.compare("\"Auto\"") == 0) {
        cm = peripherals::ClampMode::BCP;
    } else if (dto.compare("\"Manual\"") == 0) {
        cm = peripherals::ClampMode::MANUAL;
    } else {
        status->status = "Bad request";
        status->code = 400;
        status->message = "Invalid json content. clampMode should be either \"BCP\" or \"Manual\". Incl. quotation marks, case-sense.";
        return status;
    }

    try {
        PeriheralsDriver driver;
        driver.get().set_clamp_mode(cm);
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to peripheral service!";
    }
    return status;
}

std::string PeripheralsService::clamp_all_get(){
    std::string res = "";
    try {
        PeriheralsDriver driver;
        peripherals::ClampMode::type clampMode = driver.get().get_clamp_mode();
        json elem;
        elem["30f"] = (driver.get().get_clamps_30f()) ? "on" : "off";
        elem["30b"] = (driver.get().get_clamps_30b()) ? "on" : "off";
        elem["30"] = (driver.get().get_clamps_30()) ? "on" : "off";

        switch (clampMode) {
            case peripherals::ClampMode::BCP:
                elem["clampMode"] = "Auto";
                res = elem.dump();
                break;
            case peripherals::ClampMode::MANUAL:
                elem["clampMode"] = "Manual";
                res = elem.dump();
                break;
            default:
                break;
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;
}

std::string PeripheralsService::clamp_30_get(){
    std::string res = "";

    try {
        PeriheralsDriver driver;
        res = (driver.get().get_clamps_30()) ? "\"on\"" : "\"off\"";
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;

}

std::string PeripheralsService::clamp_30b_get(){
    std::string res = "";
    try {
        PeriheralsDriver driver;
        res = (driver.get().get_clamps_30b()) ? "\"on\"" : "\"off\"";
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;
}

std::string PeripheralsService::clamp_30f_get(){
    std::string res = "";
    try {
        PeriheralsDriver driver;
        res = (driver.get().get_clamps_30f()) ? "\"on\"" : "\"off\"";
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;
}

std::string PeripheralsService::clamp_30_update(const std::string body){
    std::string res = "";
    try {
        bool cm;
        if ((cm = (body.compare("\"on\"") == 0)) || (body.compare("\"off\"") == 0)) {
            PeriheralsDriver driver;
            driver.get().set_clamp30(cm);
            res = body;
        } else {
            res = "Invalid json content. clamp values are \"on\" or \"off\" (case-sensitive)";
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;
}

std::string PeripheralsService::clamp_30b_update(const std::string body){
    std::string res = "";
    try {
        bool cm;
        if ((cm = (body.compare("\"on\"") == 0)) || (body.compare("\"off\"") == 0)) {
            PeriheralsDriver driver;
            driver.get().set_clamp30b(cm);
            res = body;
        } else {
            res = "Invalid json content. clamp values are \"on\" or \"off\" (case-sensitive)";
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;
}

std::string PeripheralsService::clamp_30f_update(const std::string body){
    std::string res = "";
    try {
        bool cm;
        if ((cm = (body.compare("\"on\"") == 0)) || (body.compare("\"off\"") == 0)) {
            PeriheralsDriver driver;
            driver.get().set_clamp30f(cm);
            res = body;
        } else {
            res = "Invalid json content. clamp values are \"on\" or \"off\" (case-sensitive)";
        }
    } catch (...) {
        LOG("Cannot establish connection to testbench service!")
    }
    return res;
}

oatpp::Object<IosidDto> PeripheralsService::ios_id_get(uint8_t idx){
    auto status = oatpp::Object<IosidDto>::createShared();
    try {
        peripherals::IO io;
        PeriheralsDriver driver;
        driver.get().get_io(io, 0, idx);
        switch(io.status) {
            case peripherals::IoState::HIGH:
                status->status = "high";
                break;
            case peripherals::IoState::LOW:
                status->status = "low";
                break;
            default:
                // should never be here though.
                status->status = "unknown";
        }
    }catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return status;
}

bool is_external_use_allowed(const uint8_t exp, const uint8_t id){
    switch(exp){
        case IO_EXPANDER_0:
            switch (id) {
                case 4:  // GPIO1
                case 5:  // GPIO2
                case 18: // GPIO3
                case 19: // GPIO4
                case 24: // GPIO5
                case 25: // GPIO6
                case 29: // Bonnet
                    return true;
                default:
                    return false;
            }
        break;
        case IO_EXPANDER_1:
        default:
            return false;
    }
}

oatpp::Object<IosidDto> PeripheralsService::ios_id_update(uint8_t id, const bool value){
    auto status = oatpp::Object<IosidDto>::createShared();
    bool res = false;
    try {
        if (is_external_use_allowed(IO_EXPANDER_0, id)) {
            PeriheralsDriver driver;
            res = driver.get().set_io(IO_EXPANDER_0, id, value);
        } else {
            LOG("Command failed to execute. Unknown I/O status intended.")
        }
        status->status = (res) ? "high" : "low";
    }  catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return status;
}


std::string PeripheralsService::microphone_get(){
    std::string res;
    try {
        peripherals::Microphone mic;
        PeriheralsDriver driver;
        driver.get().get_microphone(mic);
        switch (mic.type) {
            case peripherals::MicrophoneType::NO_WAVE:
                res = "\"No WAVE\"";
                break;
            case peripherals::MicrophoneType::WAVE:
                res = "\"WAVE\"";
                break;
            default:
                res = "\"Received unmapped microphone state\"";
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return res;
}

std::string PeripheralsService::microphone_update(const std::string body) {
    std::string response = "";
    peripherals::Microphone mc;

    if (body == "\"No WAVE\"") {
        mc.type = peripherals::MicrophoneType::NO_WAVE;
    } else if (body == "\"WAVE\"") {
        mc.type = peripherals::MicrophoneType::WAVE;
    } else {
        return "Invalid json content. Content should be either \"No WAVE\" or \"WAVE\" (case-sensitive).";
    }

    try {
        PeriheralsDriver driver;
        driver.get().set_microphone(mc);
        response = body;
        } catch (...) {
            LOG("Cannot establish connection to peripheral service!");
        }
    return response;
}


std::string PeripheralsService::speakermute_get(){
    std::string result = "";
    try {
        PeriheralsDriver driver;
        if (driver.get().is_speaker_muted()) {
            result = "true";
        } else {
            result = "false";
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return result;
}


std::string PeripheralsService::speakermute_post(){
    std::string result = "";
    try {
        PeriheralsDriver driver;
        result = driver.get().set_mute_status() ? "true" : "false";
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return result;
}

std::string PeripheralsService::speakermute_update(){
    std::string params = "";
    try {
        PeriheralsDriver driver;
        if (!driver.get().is_speaker_muted()) {
            driver.get().set_mute_status();
            params = "true";
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!");
    }
    return params;
}

std::string PeripheralsService::speakerunmute_update(){
    std::string params = "";
    try {
        PeriheralsDriver driver;
        if (driver.get().is_speaker_muted()){
            driver.get().set_mute_status();
            params = "false";
        }

    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return params;
}

std::string PeripheralsService::speaker_get(){
    std::string response;
    try {
        peripherals::Speaker spk;
        PeriheralsDriver driver;
        driver.get().get_speaker(spk);
        switch (spk.type) {
            case peripherals::SpeakerType::RAM:
                response = "\"RAM\"";
                break;
            case peripherals::SpeakerType::BOOSTER:
                response = "\"BOOSTER\"";
                break;
            default:
                break;
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return response;
}

std::string PeripheralsService::speaker_update(std::string body){
    std::string res = "";
    peripherals::Speaker spk;

     // Validation
    if (body == "\"RAM\"") {
        spk.type = peripherals::SpeakerType::RAM;
    } else if (body == "\"BOOSTER\"") {
        spk.type = peripherals::SpeakerType::BOOSTER;
    } else {
        return "Invalid json content. Content should be either \"RAM\" or \"BOOSTER\" (case-sensitive).";
    }

    try {
        PeriheralsDriver driver;
        driver.get().set_speaker(spk);
        res =  body;
    } catch (...) {
        LOG("Cannot establish connection to peropherals service!");
    }
    return res;
}

oatpp::Object<StatusDto> PeripheralsService::start_stop_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().press_startstop_from_ui();
        status->code = 204;
    } catch (...) {
	    status->code = 500;
        LOG("Cannot establish connection to peripherals service!")
    }
    return status;
}


std::string PeripheralsService::can2bcp_get(){
    std::string response = "";
    try {
        peripherals::CAN2BCP c2b;
        PeriheralsDriver driver;
        driver.get().get_can2bcp(c2b);
        switch (c2b.type) {
            case peripherals::CAN2BCPState::OPEN:
                response = "\"open\"";
                break;
            case peripherals::CAN2BCPState::CLOSE:
                response = "\"close\"";
                break;
            default:
                response = "Received unmapped CAN2BCP state.";
        }
    } catch (...) {
        LOG("Cannot establish connection to peripherals service!")
    }
    return response;
}

std::string PeripheralsService::can2bcp_update(std::string body){
    std::string response = "";
    peripherals::CAN2BCP c2b;

    // Validation
    if (body == "\"open\"") {
        c2b.type = peripherals::CAN2BCPState::OPEN;
    } else if (body == "\"close\"") {
        c2b.type = peripherals::CAN2BCPState::CLOSE;
    } else {
        return "Invalid json content. Content should be either \"open\" or \"close\" (case-sensitive).";
    }

    try {
        PeriheralsDriver driver;
        driver.get().set_can2bcp(c2b);
        response = body;
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!");
    }
    return response;
}


std::string PeripheralsService::obdeth_wakeup_get(){
  std::string response = "";
    try {
        peripherals::IO io;
        PeriheralsDriver driver;
        driver.get().get_io(io, 0, 28);

        if (io.status == peripherals::IoState::HIGH) {
            response = "\"high\"";
        } else if (io.status == peripherals::IoState::LOW) {
            response = "\"low\"";
        } else {
            response = "Command failed to execute. Unknown IO status intended";
        }
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!")
    }
    return response;
}

oatpp::Object<StatusDto> PeripheralsService::ethernet_wakeup_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        if (driver.get().send_io_pulse(0, 27, 500)) {
            status->code = 204;
        } else {
            status->code = 500;
            status->status = "Internal Server Error";
            status->message = "Error while sending ETH wakeup pulse.";
        }
    } catch (...) {
        status->code = 500;
        status->status = "Internal Server Error";
        status->message = "Cannot establish connection to peripherals service!";
        LOG("Cannot establish connection to peripherals service!")
    }
    return status;
}

std::string PeripheralsService::obdeth_update(std::string dto) {
    std::string response = "";
    try {
        PeriheralsDriver driver;
        response = driver.get().set_io(IO_EXPANDER_0, 28, (dto.compare("\"high\"") == 0)) ? "\"high\"": "\"low\"";
    } catch (...) {
        LOG("Cannot establish connection to peripheral service!");
    }
    return response;
}

oatpp::Object<StatusDto> PeripheralsService::ecall_post(const std::string body){
    auto status = StatusDto::createShared();

    try {
        PeriheralsDriver driver;
        // Validation

std::cout << __func__ << " test: " << body << " !" << std::endl;
        if (body.find("on") != std::string::npos) {
            if (driver.get().set_io(IO_EXPANDER_0, 8, true)) {
                   status->code = 204;
            } else {
                status->code = 500;
                status->status = "Internal Server Error";
                status->message =  "Error while setting eCall on.";
            }
        } else if (body.find("off") != std::string::npos) {
            if (!driver.get().set_io(IO_EXPANDER_0, 8, false)) {
                status->code = 204;
            } else {
                status->code = 500;
                status->status = "Internal Server Error";
                status->message =  "Error while setting eCall off.";
            }
        } else if (body.find("pulse") != std::string::npos) {
            if (driver.get().send_io_pulse(IO_EXPANDER_0, 8, 350)) {
                status->code = 204;
            } else {
                status->code = 500;
                status->status = "Internal Server Error";
                status->message =  "Error while sending eCall pulse.";
            }
        } else {
            status->code = 400;
            status->status = "Bad request";
            status->message = "Invalid json content. Content should be either \"on\", \"off\" or \"pulse\" (case-sensitive).";
        }
    } catch (...) {
        status->code = 500;
        status->status = "Internal Server Error";
        status->message = "Cannot establish connection to peripherals service!";
        LOG("Cannot establish connection to peripherals service!")
    }
    return status;
}


oatpp::Object<StatusDto> PeripheralsService::internalecall_on_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().set_io(IO_EXPANDER_0, 12, true);
        status->code = 204;
    } catch (...) {
        status->code = 500;
        status->status = "Internal Server Error";
        status->message = "Cannot establish connection to peripherals service!";
        LOG("Cannot establish connection to peripherals service!")
    }
    return status;
}


oatpp::Object<StatusDto> PeripheralsService::internalecall_off_post(){
    auto status = StatusDto::createShared();
    try {
        PeriheralsDriver driver;
        driver.get().set_io(IO_EXPANDER_0, 12, false);
        status->code = 204;
    } catch (...) {
        status->code = 500;
        status->status = "Internal Server Error";
        status->message = "Cannot establish connection to peripherals service!";
        LOG("Cannot establish connection to peripherals service!")
    }
    return status;
}

std::string PeripheralsService::internalecall_status_get(){
   std::string res;
   try {
        peripherals::IO io;
        PeriheralsDriver driver;
        driver.get().get_io(io, 0, 12);
        switch(io.status) {
            case peripherals::IoState::HIGH:
                res = "true";
                internalEcallConnected = true;
                break;
            case peripherals::IoState::LOW:
                res = "false";
                internalEcallConnected = false;
                break;
            default:
                res = "unknown";
        }
    }
    catch (...) {
        LOG("Cannot establish connection to peripherals service!")
    }
    return res;
}


std::string map_mayday_status(peripherals::LedState::type state) {
        switch (state)
        {
        case peripherals::LedState::OFF:
            return "off";
        break;
        case peripherals::LedState::ON:
            return "on";
        break;
        case peripherals::LedState::f_1Hz:
            return "f_1Hz";
        break;
        case peripherals::LedState::f_2Hz:
            return "f_2Hz";
        break;
        default:
            std::cout << "Warning! Unhandled LED state!" << std::endl;
            return "off";
        }
}

oatpp::Object<MaydaystatusDto> PeripheralsService::mayday_status_get(){
    auto status = oatpp::Object<MaydaystatusDto>::createShared();
    try
    {
        peripherals::MayDayStatus mayday;
        PeriheralsDriver driver;
        driver.get().get_mayday(mayday);

        //{on, off, f_1Hz, f_2Hz)
        status->green = map_mayday_status(mayday.green).c_str();
        status->red = map_mayday_status(mayday.red).c_str();
    } catch (...) {
        LOG("Cannot establish connection to peripherals service!")
    }
    return status;
}

std::string PeripheralsService::ports_get() {
    std::string ports = "";

    try {
        PeriheralsDriver driver;
        driver.get().get_all_ports(ports);
    } catch (...) {
       LOG("Cannot establish connection to peripherals service!")
    }
    return ports;
}

std::string PeripheralsService::portid_get(const uint16_t i_dec) {
    std::string port = "";

    try {
        PeriheralsDriver driver;
        driver.get().get_port(port, i_dec);
    } catch (...) {
       LOG("Cannot establish connection to testbench service!")
    }
    return port;
}

std::string PeripheralsService::portid_update(const uint16_t i_dec, std::string body) {
    peripherals::portUpdateResp update_resp;
    std::string status = "";

    try {
        PeriheralsDriver driver;
        driver.get().update_port(update_resp, body, i_dec);
        if(200 == update_resp.statusCode){
            status = update_resp.payload.c_str();
        }
    } catch (...) {
        LOG("Cannot establish connection to peripherals service!")
    }
    return status;
}

bool PeripheralsService::trigger_button(const uint8_t id) {
    bool result = true;
    try {
        PeriheralsDriver driver;
        driver.get().trigger_button(id);
    } catch (...) {
        LOG("Cannot establish connection to peripherals service!")
        result = false;
    }
    return result;
}

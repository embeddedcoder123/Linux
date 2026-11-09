#include "system_monitor_service.h"
#include "../../include/json/json.hpp"
#include "../../common/system_monitor_driver.h"
#include <iostream>
#include <vector>
#include <sstream>

using json = nlohmann::json;

SystemMonitorService::SystemMonitorService() {}

oatpp::Object<StatusDto> SystemMonitorService::custom_text_update(const oatpp::Object<CustomTextDto> dto) {
    sysmon::responseType response;

    auto status = StatusDto::createShared();

    try {
        SystemMonitorDriver client;
        client.get().put_custom_text(response, dto->customText->std_str());
        status->status = "OK";
        status->code = response.statusCode;
        status->message = response.payload.c_str();
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to System Monitor service!";
    }
    return status;
}

oatpp::Object<CustomTextDto> SystemMonitorService::custom_text_get() {
    auto status = CustomTextDto::createShared();
    try {
        std::string rec_text;
        SystemMonitorDriver client;
        client.get().get_custom_text(rec_text);
        status->customText = rec_text.c_str();
    } catch (...) {
    }
    return status;
}

oatpp::List<oatpp::Object<SystemInfoDto>> SystemMonitorService::system_info_get() {
    auto status = oatpp::List<oatpp::Object<SystemInfoDto>>::createShared();
    try {
        std::string raw_sys_info;
        SystemMonitorDriver client;
        client.get().get_system_info_json(raw_sys_info);
        json json_sys_info = json::parse(raw_sys_info);
        for(auto &elem : json_sys_info) {
            auto item = SystemInfoDto::createShared();
	    item->name = elem.value<std::string>("name", "").c_str();
	    item->value = elem.value<std::string>("value", "").c_str();
            status->push_back(item);
        }
    } catch (...) {
    }
    return status;
}


oatpp::Object<StatusDto> SystemMonitorService::factory_reset_post() {

    auto status = StatusDto::createShared();
    try {
        SystemMonitorDriver client;
        client.get().factory_reset();
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to System Monitor service!";
    }
    return status;
}

oatpp::Object<StatusDto> SystemMonitorService::reboot_post() {
    auto status = StatusDto::createShared();
    try {
        SystemMonitorDriver client;
        client.get().reboot();
        status->code = 204;
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to System Monitor service!";
    }
    return status;
}

void SystemMonitorService::set_time(const oatpp::Object<TimeDto> dto) {
    common::exec("date -s \""+dto->date->std_str()+"T"+dto->time->std_str()+"\"");
}

oatpp::Object<TimeDto> SystemMonitorService::get_time() {
    oatpp::Object<TimeDto> result = TimeDto::createShared();
    std::string rfc_date = common::exec("date --rfc-3339=second");
    if(rfc_date.size() > 19) {
        rfc_date = rfc_date.substr(0,19);
        std::vector<std::string> time_vec;
        std::stringstream ss(rfc_date);
        std::string temp;
        while(getline(ss, temp, ' ')) {
            time_vec.push_back(temp);
        }
        if(time_vec.size() == 2) {
            result->date = time_vec[0].c_str();
            result->time = time_vec[1].c_str();
        }
    }  
    std::cout << rfc_date << std::endl;
    return result;
}

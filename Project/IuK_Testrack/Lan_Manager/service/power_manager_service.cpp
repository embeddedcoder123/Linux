#include "power_manager_service.h"
#include "../../include/json/json.hpp"
#include "../../common/power_manager_driver.h"
#include <iostream>
#include <vector>

using json = nlohmann::json;

PowerManagerService::PowerManagerService() {}

oatpp::List<oatpp::Object<PowerSuppliesDto>> PowerManagerService::power_supplies_get() {
    auto status = oatpp::List<oatpp::Object<PowerSuppliesDto>>::createShared();
    try {
        std::vector<power_manager::PowerSupply> supplies;
        PowerManagerDriver driver;
        driver.get().get_power_supplies(supplies);
        json elems;
        for (const auto &elem : supplies) {
            auto item = PowerSuppliesDto::createShared();
            item->id = elem.id;
            item->name = elem.name.c_str();
            item->voltage = elem.voltage;
            item->current = elem.current;
            item->isControllable = elem.isControllable;
            status->push_back(item);
       }
    } catch (...) {
    }
    return status;
}

oatpp::Object<StatusDto> PowerManagerService::power_supplies_update(const uint8_t ps_id, const uint16_t voltage) {
    power_manager::PowerSupply response;

    auto status = StatusDto::createShared();

    try {
        if (voltage > 1800) {
            status->status = "Bad request";
            status->code = 400;
            status->message = "Voltage should be between 0V and 18V";
        } else if (is_powersupply_available(ps_id)) {
            PowerManagerDriver driver;
            driver.get().set_voltage(ps_id, voltage);
            status->status = "";
            status->code = 204;
            status->message = "";
        } else {
            status->status = "Not found";
            status->code = 404;
            status->message = "Power supply with such id is unavailable.";
        }
    } catch (...) {
        status->status = "Internal server error";
        status->code = 500;
        status->message = "Cannot establish connection to power manager service!";
    }
    return status;
}

bool PowerManagerService::is_powersupply_available(int id){
    static bool checked = false;
    static bool is_var_avaliable = false;
    bool result = false;
    if(!checked){
        try {
            std::vector<power_manager::PowerSupply> supplies;
            PowerManagerDriver driver;
            driver.get().get_power_supplies(supplies);
            for (auto it = supplies.begin(); it != supplies.end(); ++it) {
                if(it->id == 1) {
                    is_var_avaliable = true;
                    break;
                }
            }
        } catch (...) {}
        checked = true;
    }

    switch (id)
    {
        case 1:
            result = is_var_avaliable;
            break;
        case -1:
        case 0:
        case 3:
            result = true;
            break;
        default:
            break;
    }
    return result;
}
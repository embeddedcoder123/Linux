#include "virtual_port_abstract.h"
#include <iostream>

void vport::VirtualPortAbstract::set_delay(uint16_t cable_id, uint32_t delay) {
    if(cable_id == port_data.cable_id) {
        port_data.delay_time = delay;
    }
}

vport::port_data_t vport::VirtualPortAbstract::get() {
    return port_data;
}

bool vport::VirtualPortAbstract::get(uint16_t id, vport::port_data_t &port) {
    bool found = false;
    if(id == port_data.id) {
        port = port_data;
        port.power_on = (port_data.power_supply == -1) ? false : port_data.power_on;
        found = true;
    }

    return found;
}
bool vport::VirtualPortAbstract::used_id(uint8_t id) {
    return port_data.id == id;
}

void vport::VirtualPortAbstract::set_const_efuse(uint16_t cable_id, uint64_t efuse) {
    if(cable_id == port_data.cable_id) {
        set_efuse(port_data.id, efuse);
        port_data.efuse_editable = false;
    }
}

bool vport::VirtualPortAbstract::get_subnets(uint16_t id, uint64_t &assign, uint64_t &available){
    bool result = false;
    if(port_data.id == id ) {
        assign = port_data.efuse;
        available = efuse_mask;
        result = true;
    }
    return result;
}

void vport::VirtualPortAbstract::set_default_set() {
        cable_name = "---";
        clamp_mask = 0;
        efuse_mask = 0;
        port_data.device_name = "---";
//        port_data.efuse_editable = true;
        port_data.efuse = 0x00F0000080000000;
        port_data.status = false;
        port_data.power_on = false;
        port_data.cable_id = 0;
        port_data.delay_time = 5000;
}

bool vport::VirtualPortAbstract::is_ruko() {
    bool result = false;
    switch (port_data.cable_id) {
        case 122:
        case 125:
        case 121:
        case 123:
        case 124:
            result = true;
            break;
        default:
            result = false;
    }
    return result;
}

void vport::VirtualPortAbstract::clamp_sel_set_30b(uint16_t id, bool set) {}

vport::VirtualPortAbstract::VirtualPortAbstract(port_data_t port_data) : port_data(port_data) {}

#include "virtual_port_standard_bcp.h"

#include <string>
#include <iostream>

vport::VirtualPortStandardBcp::VirtualPortStandardBcp(port_data_t port_data) : vport::VirtualPortAbstract(port_data) {
    set_power_supply(port_data.id, port_data.power_supply);
    set_clamp_mask(false, false, false);
    set_umess(port_data.id, port_data.umess);
    vport::VirtualPortAbstract::port_data.efuse_visible = false;
    vport::VirtualPortAbstract::port_data.efuse_editable = false;
}

bool vport::VirtualPortStandardBcp::update_internal(bool enable) {
    bool temp = vport::VirtualPortAbstract::port_data.status;
    if(!enable) {
        vport::VirtualPortAbstract::set_default_set();
    }
    return (vport::VirtualPortAbstract::port_data.status = enable) && (temp != enable);
}

void vport::VirtualPortStandardBcp::update_cable_name(std::string name, uint16_t cable_id) {
    if(name.size() > 0) cable_name = name;
    vport::VirtualPortAbstract::port_data.cable_id = cable_id;
    if("---" == port_data.device_name) {
        vport::VirtualPortAbstract::port_data.device_name = cable_name;
    }
}

bool vport::VirtualPortStandardBcp::update(uint8_t clamp_set){
    return false;
}

bool vport::VirtualPortStandardBcp::update(uint64_t payload){
    return false;
}

uint8_t vport::VirtualPortStandardBcp::get_raw_data() {
    return ((raw_data & 0x07) | ((vport::VirtualPortAbstract::port_data.power_supply != OFF) ? vport::VirtualPortAbstract::clamp_mask : 0x00U)) & 0x3F ;
}

bool vport::VirtualPortStandardBcp::set_power_supply(uint8_t id, power_sel_t ps) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) {
        return false;
    }
    uint8_t old_set = get_raw_data();
    vport::VirtualPortAbstract::port_data.power_supply = ps;
    switch(ps) {
        case OFF:
            raw_data = 0x00U;
        break;
        case FIX:
            raw_data &= 0x38U;
            vport::VirtualPortAbstract::port_data.umess = false;
        break;
        case VAR:
            raw_data &= 0x38U;
            raw_data |= 0x01U;
            vport::VirtualPortAbstract::port_data.umess = false;
        break;
        case EXT:
            raw_data &= 0x38U;
            raw_data |= 0x02U;
            vport::VirtualPortAbstract::port_data.umess = false;
    }
    vport::VirtualPortAbstract::port_data.power_on = (get_raw_data() & 0x38U);
    return old_set != get_raw_data();
}

bool vport::VirtualPortStandardBcp::set_efuse(uint8_t id, uint64_t efuse) {
    return false;
}

bool vport::VirtualPortStandardBcp::set_umess(uint8_t id, bool umess) {
    if(((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) || !vport::VirtualPortAbstract::port_data.umess_available) {
        return false;
    }
    uint8_t old_set = get_raw_data();
    vport::VirtualPortAbstract::port_data.umess = umess;
    if(umess) {
        raw_data &= 0x38U;
        raw_data |= 0x04;
        vport::VirtualPortAbstract::port_data.power_supply = OFF;
    } else {
        raw_data &= 0x38U;
    }
    vport::VirtualPortAbstract::port_data.power_on = (get_raw_data() & 0x38U);
    return old_set != get_raw_data();
}

void vport::VirtualPortStandardBcp::set_device_name(uint8_t id, std::string name) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) == id) {
        if( (name.size() == 0) || ("---" == name)) {
            vport::VirtualPortAbstract::port_data.device_name = cable_name;
        } else {
            vport::VirtualPortAbstract::port_data.device_name = name;
        }
    }
}

bool vport::VirtualPortStandardBcp::set_clamp_mask(bool c30, bool c30b, bool c30f){
    uint8_t old_set = get_raw_data();
    clamp_mask = 0;
    // raw_data &= 0x07U;
    if(c30) clamp_mask |= CLAMP_MASK_30;
    if(c30b) clamp_mask |= CLAMP_MASK_30B;
    if(c30f) clamp_mask |= CLAMP_MASK_30F;
    vport::VirtualPortAbstract::port_data.power_on = (get_raw_data() & 0x38U);
    return old_set != get_raw_data();
}

bool vport::VirtualPortStandardBcp::is_connected() {
    return vport::VirtualPortAbstract::port_data.status;
}

bool vport::VirtualPortStandardBcp::set_mamual_mode(bool is_manual) {
    return false;
}

bool vport::VirtualPortStandardBcp::update_delay() {
    return false;
}

bool vport::VirtualPortStandardBcp::get_subnets(uint16_t id, uint64_t &assign, uint64_t &available) {
    return false;
}

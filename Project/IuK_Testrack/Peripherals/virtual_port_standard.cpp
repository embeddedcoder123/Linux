#include "virtual_port_standard.h"

#include <string>
#include <iostream>

vport::VirtualPortStandard::VirtualPortStandard(port_data_t port_data) : vport::VirtualPortAbstract(port_data) {
    set_power_supply(port_data.id, port_data.power_supply);
    set_clamps(false);
    set_umess(port_data.id, port_data.umess);
}

bool vport::VirtualPortStandard::update_internal(bool enable) {
    bool temp = vport::VirtualPortAbstract::port_data.status;
    if(!enable) {
        vport::VirtualPortAbstract::set_default_set();
    }
    return (vport::VirtualPortAbstract::port_data.status = enable) && (temp != enable);
}

void vport::VirtualPortStandard::update_cable_name(std::string name, uint16_t cable_id) {
    if(name.size() > 0) cable_name = name;
    vport::VirtualPortAbstract::port_data.cable_id = cable_id;
    if("---" == port_data.device_name) {
        vport::VirtualPortAbstract::port_data.device_name = cable_name;
    }
}

bool vport::VirtualPortStandard::update(uint8_t clamp_set){
    return set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_set);
}

bool vport::VirtualPortStandard::update(uint64_t payload){
    bool result = false;
    vport::VirtualPortAbstract::efuse_mask = payload;
    if(!is_manual_mode && !(is_delay_on = ((vport::VirtualPortAbstract::efuse_mask & port_data.efuse) == 0))) {
        result = set_clamps(true);
    }
    return result;
}

uint8_t vport::VirtualPortStandard::get_raw_data() {
    return raw_data;
}

bool vport::VirtualPortStandard::set_power_supply(uint8_t id, power_sel_t ps) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) {
        return false;
    }
    uint8_t old_set = raw_data;
    vport::VirtualPortAbstract::port_data.power_supply = ps;
    switch(ps) {
        case OFF:
            set_clamps(false);
        break;
        case FIX:
            raw_data &= 0x38;
            vport::VirtualPortAbstract::port_data.umess = false;
        break;
        case VAR:
            raw_data &= 0x38;
            raw_data |= 0x01;
            vport::VirtualPortAbstract::port_data.umess = false;
        break;
        case EXT:
            raw_data &= 0x38;
            raw_data |= 0x02;
            vport::VirtualPortAbstract::port_data.umess = false;
    }
    if(is_manual_mode) {
        set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_mask);
    } else {
        set_clamps(vport::VirtualPortAbstract::efuse_mask & vport::VirtualPortAbstract::port_data.efuse);
    }
    return old_set != raw_data;
}

bool vport::VirtualPortStandard::set_efuse(uint8_t id, uint64_t efuse) {
    if(((vport::VirtualPortAbstract::port_data.id & 0x0F) != id)
        || !vport::VirtualPortAbstract::port_data.efuse_editable) {
        return false;
    }
    vport::VirtualPortAbstract::port_data.efuse = efuse;
    bool result = false;
    if(is_manual_mode) {
        result = set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_mask);
    } else {
        result = set_clamps(vport::VirtualPortAbstract::efuse_mask & vport::VirtualPortAbstract::port_data.efuse);
    }
    return result;
}

bool vport::VirtualPortStandard::set_umess(uint8_t id, bool umess) {
    if(((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) || !vport::VirtualPortAbstract::port_data.umess_available) {
        return false;
    }
    uint8_t old_set = raw_data;
    vport::VirtualPortAbstract::port_data.umess = umess;
    if(umess) {
        raw_data &= 0xC0;
        raw_data |= 0x04;
        vport::VirtualPortAbstract::port_data.power_supply = OFF;
    } else {
        raw_data &= 0xFB;
    }
    return old_set != raw_data;
}

void vport::VirtualPortStandard::set_device_name(uint8_t id, std::string name) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) == id) {
        if( (name.size() == 0) || ("---" == name)) {
            vport::VirtualPortAbstract::port_data.device_name = cable_name;
        } else {
            vport::VirtualPortAbstract::port_data.device_name = name;
        }
    }
}

bool vport::VirtualPortStandard::set_clamp_mask(bool c30, bool c30b, bool c30f){
    clamp_mask = 0;
    if(c30) clamp_mask |= 0x20;
    if(c30b) clamp_mask |= 0x0F;
    if(c30f) clamp_mask |= 0x10;
    if(!is_manual_mode && c30) return false;
    return set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_mask);
}

bool vport::VirtualPortStandard::set_clamps(bool is_on){
    is_delay_on = false;
    if(clamp_mask & 0x20) {
        delay_counter = vport::VirtualPortAbstract::port_data.delay_time;
    } else {
        delay_counter = delay_qwant;
    }
    uint8_t old_set = raw_data;
    if(is_on && (vport::VirtualPortAbstract::port_data.power_supply != OFF)){
        vport::VirtualPortAbstract::port_data.power_on = true;
        raw_data |= 0x38;
    } else {
        vport::VirtualPortAbstract::port_data.power_on = false;
        raw_data &= 0x07;
    }
    return old_set != raw_data;
}

bool vport::VirtualPortStandard::is_connected() {
    return vport::VirtualPortAbstract::port_data.status;
}

bool vport::VirtualPortStandard::set_mamual_mode(bool is_manual) {
    vport::VirtualPortAbstract::is_manual_mode = is_manual;
    bool result = false;
    if(is_manual_mode) {
        result = set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_mask);
    } else {
        result = set_clamps(vport::VirtualPortAbstract::efuse_mask & vport::VirtualPortAbstract::port_data.efuse);
    }
    return result;
}

bool vport::VirtualPortStandard::update_delay() {
    bool result = false;
    if(is_delay_on) {
        delay_counter -= delay_qwant;
        if(0 == delay_counter) {
            result = set_clamps(false);
        }
    }
    return result;
}

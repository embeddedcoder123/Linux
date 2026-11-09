#include "virtual_port_display.h"
#include <string>

vport::VirtualPortDisplay::VirtualPortDisplay(port_data_t port_data, uint8_t io, ioexpanderlogic::IoExpanderLogic& io_exp) 
    : vport::VirtualPortAbstract(port_data), io_exp(io_exp), io(io) {
        set_power_supply(port_data.id, port_data.power_supply);
        set_clamps(false);
        vport::VirtualPortAbstract::port_data.status = true;
}

bool vport::VirtualPortDisplay::update_internal(bool enable) {
    return false;
}

void vport::VirtualPortDisplay::update_cable_name(std::string name, uint16_t cable_id) {
    if(name.size() > 0) cable_name = name;
    port_data.cable_id = cable_id;
    if("---" == port_data.device_name) {
        vport::VirtualPortAbstract::port_data.device_name = cable_name;
    }
}

bool vport::VirtualPortDisplay::update(uint8_t clamp_set){
    set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_set);
    return false;
}

bool vport::VirtualPortDisplay::update(uint64_t payload){
    vport::VirtualPortAbstract::efuse_mask = payload;
    if(!is_manual_mode && !(is_delay_on = !(vport::VirtualPortAbstract::efuse_mask & port_data.efuse))) {
        set_clamps(true);
    }
    return false;
}

uint8_t vport::VirtualPortDisplay::get_raw_data() {
    return 0x00;
}

bool vport::VirtualPortDisplay::set_power_supply(uint8_t id, power_sel_t ps) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) {
        return false;
    }

    vport::VirtualPortAbstract::port_data.power_supply = ps;
    switch(ps) {
        case OFF:
            set_clamps(false);
        break;
        case FIX:
        case VAR:
        case EXT:
        break;
    }
    if(is_manual_mode) {
        set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_mask);
    } else {
        set_clamps(vport::VirtualPortAbstract::efuse_mask & port_data.efuse);
    }
    return false;
}

bool vport::VirtualPortDisplay::set_efuse(uint8_t id, uint64_t efuse) {
    if(((vport::VirtualPortAbstract::port_data.id & 0x0F) != id)
        || !vport::VirtualPortAbstract::port_data.efuse_editable) {
        return false;
    }
    vport::VirtualPortAbstract::port_data.efuse = efuse;
    if(is_manual_mode) {
        set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_mask);
    } else {
        set_clamps(vport::VirtualPortAbstract::efuse_mask & port_data.efuse);
    }
    return false;
}

bool vport::VirtualPortDisplay::set_umess(uint8_t id, bool umess) {
    if(((port_data.id & 0x0F) != id) || !port_data.umess_available) {
        return false;
    }
    port_data.umess = false;
    port_data.umess_available = false;
    return false;
}

void vport::VirtualPortDisplay::set_device_name(uint8_t id, std::string name) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) == id) {
        if( (name.size() == 0) || ("---" == name)) {
            vport::VirtualPortAbstract::port_data.device_name = cable_name;
        } else {
            vport::VirtualPortAbstract::port_data.device_name = name;
        }
    }
}

bool vport::VirtualPortDisplay::set_clamp_mask(bool c30, bool c30b, bool c30f){
    clamp_mask = 0;
    if(c30) clamp_mask |= 0x20;
    if(c30b) clamp_mask |= 0x0F;
    if(c30f) clamp_mask |= 0x10;
    if(!is_manual_mode && c30) return false;
    set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_mask);
    return false;
}

bool vport::VirtualPortDisplay::set_clamps(bool is_on){
    is_delay_on = false;
    if(clamp_mask & 0x20) {
        delay_counter = vport::VirtualPortAbstract::port_data.delay_time;
    } else {
        delay_counter = delay_qwant;
    }
    vport::VirtualPortAbstract::port_data.power_on = is_on && (vport::VirtualPortAbstract::port_data.power_supply != OFF);
    io_exp.set_logical_io_state(1, io, vport::VirtualPortAbstract::port_data.power_on);
    return false;
}

bool vport::VirtualPortDisplay::is_connected() {
    vport::VirtualPortAbstract::port_data.status = true;
    return true;
}

bool vport::VirtualPortDisplay::set_mamual_mode(bool is_manual) {
    vport::VirtualPortAbstract::is_manual_mode = is_manual;
    if(vport::VirtualPortAbstract::is_manual_mode) {
        set_clamps(((vport::VirtualPortAbstract::port_data.efuse >> 52) & 0x3F) & clamp_mask);
    } else {
        set_clamps(vport::VirtualPortAbstract::efuse_mask & vport::VirtualPortAbstract::port_data.efuse);
    }
    return false;
}

bool vport::VirtualPortDisplay::update_delay() {
    bool result = false;
    if(is_delay_on) {
        delay_counter -= delay_qwant;
        if(0 == delay_counter) {
            result = set_clamps(false);
        }
    }
    return result;
}

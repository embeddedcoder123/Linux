#include "virtual_port_display_bcp.h"
#include <string>

vport::VirtualPortDisplayBcp::VirtualPortDisplayBcp(port_data_t port_data, uint8_t io, ioexpanderlogic::IoExpanderLogic& io_exp) 
    : vport::VirtualPortAbstract(port_data), io_exp(io_exp), io(io) {
        set_power_supply(port_data.id, port_data.power_supply);
        set_clamp_mask(false, false, false);
        vport::VirtualPortAbstract::port_data.status = true;
        vport::VirtualPortAbstract::port_data.efuse_visible = false;
        vport::VirtualPortAbstract::port_data.efuse_editable = false;
        vport::VirtualPortAbstract::port_data.clamp_sel_availabel = true;
        vport::VirtualPortAbstract::port_data.clamp_selection = clamp_selection::C_30;
}

bool vport::VirtualPortDisplayBcp::update_internal(bool enable) {
    return false;
}

void vport::VirtualPortDisplayBcp::update_cable_name(std::string name, uint16_t cable_id) {
    if(name.size() > 0) cable_name = name;
    port_data.cable_id = cable_id;
    if("---" == port_data.device_name) {
        vport::VirtualPortAbstract::port_data.device_name = cable_name;
    }
}

bool vport::VirtualPortDisplayBcp::update(uint8_t clamp_set){
    return false;
}

bool vport::VirtualPortDisplayBcp::update(uint64_t payload){
    return false;
}

uint8_t vport::VirtualPortDisplayBcp::get_raw_data() {
    return 0x00;
}

bool vport::VirtualPortDisplayBcp::set_power_supply(uint8_t id, power_sel_t ps) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) {
        return false;
    }
    vport::VirtualPortAbstract::port_data.power_supply = ps;
    set_clamps();
    return false;
}

bool vport::VirtualPortDisplayBcp::set_efuse(uint8_t id, uint64_t efuse) {
    return false;
}

bool vport::VirtualPortDisplayBcp::set_umess(uint8_t id, bool umess) {
    if(((port_data.id & 0x0F) != id) || !port_data.umess_available) {
        return false;
    }
    port_data.umess = false;
    port_data.umess_available = false;
    return false;
}

void vport::VirtualPortDisplayBcp::set_device_name(uint8_t id, std::string name) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) == id) {
        if( (name.size() == 0) || ("---" == name)) {
            vport::VirtualPortAbstract::port_data.device_name = cable_name;
        } else {
            vport::VirtualPortAbstract::port_data.device_name = name;
        }
    }
}

bool vport::VirtualPortDisplayBcp::set_clamp_mask(bool c30, bool c30b, bool c30f){
    clamp_mask = 0;
    if(c30) clamp_mask |= CLAMP_MASK_30;
    if(c30b) clamp_mask |= CLAMP_MASK_30B;
    if(c30f) clamp_mask |= CLAMP_MASK_30F;
    set_clamps();
    return false;
}

bool vport::VirtualPortDisplayBcp::set_clamps(){
    vport::VirtualPortAbstract::port_data.power_on = (vport::VirtualPortAbstract::port_data.power_supply != OFF) 
            && (((port_data.clamp_selection == vport::clamp_selection::C_30B) && (clamp_mask & CLAMP_MASK_30B)) 
                || ((port_data.clamp_selection == vport::clamp_selection::C_30) && (clamp_mask & CLAMP_MASK_30)));
    io_exp.set_logical_io_state(1, io, vport::VirtualPortAbstract::port_data.power_on);
    return false;
}

bool vport::VirtualPortDisplayBcp::is_connected() {
    vport::VirtualPortAbstract::port_data.status = true;
    return true;
}

bool vport::VirtualPortDisplayBcp::set_mamual_mode(bool is_manual) {
    return false;
}

bool vport::VirtualPortDisplayBcp::update_delay() {
    return false;
}

void vport::VirtualPortDisplayBcp::clamp_sel_set_30b(uint16_t id, bool set) {
    if((vport::VirtualPortAbstract::port_data.id == id) && vport::VirtualPortAbstract::port_data.clamp_sel_availabel) {
        vport::VirtualPortAbstract::port_data.clamp_selection = set ? vport::clamp_selection::C_30B : vport::clamp_selection::C_30;
        set_clamps();
    }
}

bool vport::VirtualPortDisplayBcp::get_subnets(uint16_t id, uint64_t &assign, uint64_t &available) {
    return false;
}

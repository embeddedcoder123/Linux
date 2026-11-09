#include "virtual_port_ipb.h"

#include <iostream>
#include <string>

vport::VirtualPortIpb::VirtualPortIpb(port_data_t port_data) : vport::VirtualPortStandard(port_data) {
    vport::VirtualPortAbstract::port_data.efuse_editable = false;
    vport::VirtualPortAbstract::port_data.delay_time = 0;
}

bool vport::VirtualPortIpb::update(uint8_t clamp_set){
    return false;
}

bool vport::VirtualPortIpb::update(uint64_t payload){
    vport::VirtualPortAbstract::port_data.efuse = payload;
    return false;
}

bool vport::VirtualPortIpb::set_power_supply(uint8_t id, power_sel_t ps) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) {
       return false;
    }
    uint8_t old_set = raw_data;
    vport::VirtualPortAbstract::port_data.power_supply = ps;
    switch(ps) {
        case OFF:
            vport::VirtualPortStandard::set_clamps(false);
        break;
        case FIX:
            raw_data &= 0xF8;
        break;
        case VAR:
            raw_data &= 0xF8;
            raw_data |= 0x01;
        break;
        case EXT:
            raw_data &= 0xF8;
            raw_data |= 0x02;
    }
    vport::VirtualPortStandard::set_clamps(clamp_mask & 0x20);
    return old_set != raw_data;
}

bool vport::VirtualPortIpb::set_efuse(uint8_t id, uint64_t efuse) {
        return false;
}

bool vport::VirtualPortIpb::set_umess(uint8_t id, bool umess) {
        return false;
}

bool vport::VirtualPortIpb::set_clamp_mask(bool c30, bool c30b, bool c30f){
    clamp_mask = 0;
    if(c30) clamp_mask |= 0x20;
    return vport::VirtualPortStandard::set_clamps(c30);
}

bool vport::VirtualPortIpb::set_mamual_mode(bool is_manual) {
    return false;
}

bool vport::VirtualPortIpb::get_subnets(uint16_t id, uint64_t &assign, uint64_t &available) {
    bool result = vport::VirtualPortAbstract::get_subnets(id, assign, available);
std::cout << __FILE__ << " | " << __func__ << std::endl;
    if(result) {
        available = assign;
    }
    return result;
}

#include "virtual_port_display_main_bcp.h"

#include <string>

vport::VirtualPortDisplayMainBcp::VirtualPortDisplayMainBcp(port_data_t port_data, uint8_t io, ioexpanderlogic::IoExpanderLogic& io_exp, uint8_t var, uint8_t ext)
    : vport::VirtualPortDisplayBcp(port_data, io, io_exp), var(var), ext(ext) {
        vport::VirtualPortAbstract::port_data.clamp_sel_availabel = false;
        vport::VirtualPortAbstract::port_data.clamp_selection = "N.A.";
    }

bool vport::VirtualPortDisplayMainBcp::set_power_supply(uint8_t id, power_sel_t ps) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) {
        return false;
    }

    vport::VirtualPortAbstract::port_data.power_supply = ps;
    switch(ps) {
        case OFF:
        break;
        case FIX:
            VirtualPortDisplayBcp::io_exp.set_logical_io_state(1, var, false);
            VirtualPortDisplayBcp::io_exp.set_logical_io_state(1, ext, false);
        break;
        case VAR:
            VirtualPortDisplayBcp::io_exp.set_logical_io_state(1, var, true);
            VirtualPortDisplayBcp::io_exp.set_logical_io_state(1, ext, false);
        break;
        case EXT:
            VirtualPortDisplayBcp::io_exp.set_logical_io_state(1, var, true);
            VirtualPortDisplayBcp::io_exp.set_logical_io_state(1, ext, true);
        break;
    }
    VirtualPortDisplayBcp::set_clamps();
    return false;
}



bool vport::VirtualPortDisplayMainBcp::set_clamps(){
    vport::VirtualPortAbstract::port_data.power_on = (vport::VirtualPortAbstract::port_data.power_supply != OFF) && clamp_mask;
    io_exp.set_logical_io_state(1, io, vport::VirtualPortAbstract::port_data.power_on);
    return false;
}

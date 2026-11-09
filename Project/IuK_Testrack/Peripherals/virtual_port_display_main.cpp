#include "virtual_port_display_main.h"

#include <string>

vport::VirtualPortDisplayMain::VirtualPortDisplayMain(port_data_t port_data, uint8_t io, ioexpanderlogic::IoExpanderLogic& io_exp, uint8_t var, uint8_t ext)
    : vport::VirtualPortDisplay(port_data, io, io_exp), var(var), ext(ext) {}

bool vport::VirtualPortDisplayMain::set_power_supply(uint8_t id, power_sel_t ps) {
    if((vport::VirtualPortAbstract::port_data.id & 0x0F) != id) {
        return false;
    }

    vport::VirtualPortAbstract::port_data.power_supply = ps;
    switch(ps) {
        case OFF:
            VirtualPortDisplay::set_clamps(false);
        break;
        case FIX:
            VirtualPortDisplay::io_exp.set_logical_io_state(1, var, false);
            VirtualPortDisplay::io_exp.set_logical_io_state(1, ext, false);
            VirtualPortDisplay::set_clamps(true);
        break;
        case VAR:
            VirtualPortDisplay::io_exp.set_logical_io_state(1, var, true);
            VirtualPortDisplay::io_exp.set_logical_io_state(1, ext, false);
            VirtualPortDisplay::set_clamps(true);
        break;
        case EXT:
            VirtualPortDisplay::io_exp.set_logical_io_state(1, var, true);
            VirtualPortDisplay::io_exp.set_logical_io_state(1, ext, true);
            VirtualPortDisplay::set_clamps(true);
        break;
    }
    return false;
}

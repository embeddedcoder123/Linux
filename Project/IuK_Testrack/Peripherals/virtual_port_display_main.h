#ifndef VIRTUAL_PORT_DISPLAY_MAIN_H
#define VIRTUAL_PORT_DISPLAY_MAIN_H

#include "virtual_port_display.h"
#include "ioexpanderlogic.h"

namespace vport {
    class VirtualPortDisplayMain : public VirtualPortDisplay {
    public:
        bool set_power_supply(uint8_t id, power_sel_t ps) override;
        VirtualPortDisplayMain(port_data_t port_data, uint8_t io, ioexpanderlogic::IoExpanderLogic& io_exp,  uint8_t var,  uint8_t ext);
    private:
         uint8_t var;
         uint8_t ext;
    };
}

#endif /* VIRTUAL_PORT_DISPLAY_MAIN_H */


#ifndef VIRTUAL_PORT_DISPLAY_MAIN_BCP_H
#define VIRTUAL_PORT_DISPLAY_MAIN_BCP_H

#include "virtual_port_display_bcp.h"
#include "ioexpanderlogic.h"

namespace vport {
    class VirtualPortDisplayMainBcp : public VirtualPortDisplayBcp {
    public:
        VirtualPortDisplayMainBcp(port_data_t port_data, uint8_t io, ioexpanderlogic::IoExpanderLogic& io_exp,  uint8_t var,  uint8_t ext);
        bool set_power_supply(uint8_t id, power_sel_t ps) override;
    private:
         uint8_t var;
         uint8_t ext;

         bool set_clamps() override;
    };
}

#endif /* VIRTUAL_PORT_DISPLAY_MAIN_BCP_H */


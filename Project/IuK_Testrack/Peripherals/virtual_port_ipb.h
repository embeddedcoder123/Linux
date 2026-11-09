#ifndef VIRTUAL_PORT_IPB_H
#define VIRTUAL_PORT_IPB_H

#include "virtual_port_standard.h"

namespace vport {
    class VirtualPortIpb : public VirtualPortStandard{
    public:
        bool update(uint64_t payload) override;
        bool update(uint8_t clamp_set) override;

        bool set_power_supply(uint8_t id, power_sel_t ps) override;
        bool set_efuse(uint8_t id, uint64_t efuse) override;
        bool set_umess(uint8_t id, bool umess) override;
        bool set_clamp_mask(bool c30, bool c30b, bool c30f) override;

        VirtualPortIpb(port_data_t port_data);

        bool set_mamual_mode(bool is_manual) override;

        bool get_subnets(uint16_t id, uint64_t &assign, uint64_t &available) override;
    };
}

#endif /* VIRTUAL_PORT_IPB_H */

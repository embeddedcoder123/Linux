#ifndef VIRTUAL_PORT_DISPLAY_H
#define VIRTUAL_PORT_DISPLAY_H

#include "virtual_port_abstract.h"
#include "ioexpanderlogic.h"

namespace vport {
    class VirtualPortDisplay : public VirtualPortAbstract {
    public:
        bool update_internal(bool enable) override;
        bool update(uint64_t payload) override;
        bool update(uint8_t clamp_set) override;
        void update_cable_name(std::string name, uint16_t cable_id) override;
        bool update_delay() override;
        uint8_t get_raw_data() override;

        bool set_power_supply(uint8_t id, power_sel_t ps) override;
        bool set_efuse(uint8_t id, uint64_t efuse) override;
        bool set_umess(uint8_t id, bool umess) override;
        void set_device_name(uint8_t id, std::string name) override;
        bool is_connected() override;
        bool set_clamp_mask(bool c30, bool c30b, bool c30f) override;
        bool set_mamual_mode(bool is_manual) override;

        VirtualPortDisplay(port_data_t port_data, uint8_t io, ioexpanderlogic::IoExpanderLogic& io_exp);
    protected:
        ioexpanderlogic::IoExpanderLogic& io_exp;
        bool set_clamps(bool is_on);
        const uint8_t io;
    };
}

#endif /* VIRTUAL_PORT_DISPLAY_H */


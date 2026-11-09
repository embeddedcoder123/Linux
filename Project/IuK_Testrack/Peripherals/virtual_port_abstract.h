#ifndef VIRTUAL_PORT_ABSTRACT_H
#define VIRTUAL_PORT_ABSTRACT_H

#include <string>

namespace vport {
    static const uint8_t CLAMP_MASK_30 = 0x08U;
    static const uint8_t CLAMP_MASK_30B = 0x10U;
    static const uint8_t CLAMP_MASK_30F = 0x20U;

    typedef enum power_sel {
        OFF = -1,
        FIX = 0,
        VAR = 1,
        EXT = 3
    }power_sel_t;

    struct port_data_t{
        uint16_t id = 0;
        std::string name = "";
        std::string device_name = "---";
        bool efuse_editable = true;
        bool efuse_visible = true;
        uint64_t efuse = 0x01F0000000000008;
        bool clamp_sel_availabel = false;
        std::string clamp_selection = "N.A.";
        bool status = false;
        power_sel_t power_supply = FIX;
        bool power_on = false;
        bool umess = false;
        bool umess_available = true;
        bool source_sel = true;

        uint16_t priority = 0;
        uint16_t cable_id = 0;

        uint32_t delay_time = 5000;

        bool operator<(const port_data_t& other) {return priority < other.priority;}

        port_data_t() = default;
        port_data_t(const port_data_t&) = default;
        port_data_t& operator=(const port_data_t&) = default;
        port_data_t(port_data_t&&) = default;
        port_data_t& operator=(port_data_t&&) = default;
    };

    namespace clamp_selection{
        const static std::string C_30 = "30";
        const static std::string C_30B = "30b";
    }

    class VirtualPortAbstract {
    protected:
        port_data_t port_data;
        std::string cable_name = "---";
        uint8_t clamp_mask = 0;
        uint64_t efuse_mask = 0;
        bool is_manual_mode = true;
        bool is_delay_on = false;
        uint32_t delay_counter = 0;
        const uint32_t delay_qwant = 100;

        void set_default_set();
    public:
        virtual bool update_internal(bool enable) = 0;
        virtual bool update(uint64_t payload) = 0;
        virtual bool update(uint8_t clamp_set) = 0;
        virtual void update_cable_name(std::string name, uint16_t cable_id) = 0;
        virtual bool update_delay() = 0;

        virtual uint8_t get_raw_data() = 0;
        virtual bool set_power_supply(uint8_t id, power_sel_t ps) = 0;
        virtual bool set_efuse(uint8_t id, uint64_t efuse) = 0;
        virtual void set_device_name(uint8_t id, std::string name) = 0;
        virtual bool set_umess(uint8_t id, bool umess) = 0;
        virtual bool is_connected() = 0;
        virtual bool set_clamp_mask(bool c30, bool c30b, bool c30f) = 0;
        virtual bool set_mamual_mode(bool is_manual) = 0;

        virtual void clamp_sel_set_30b(uint16_t id, bool set);

        void set_delay(uint16_t cable_id, uint32_t delay);
        port_data_t get();
        virtual bool get(uint16_t id, vport::port_data_t &port);

        bool used_id(uint8_t id);
        void set_const_efuse(uint16_t cable_id, uint64_t efuse);

        virtual bool get_subnets(uint16_t id, uint64_t &assign, uint64_t &available);

        // bool operator<(const VirtualPortAbstract& other);
        bool is_ruko();

        VirtualPortAbstract(port_data_t port_data);
    };
}
#endif /* VIRTUAL_PORT_ABSTRACT_H */

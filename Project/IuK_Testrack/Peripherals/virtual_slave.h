#ifndef VIRTUAL_SLAVE_H
#define VIRTUAL_SLAVE_H

#include <stdint.h>
#include <vector>
#include <memory>
#include <iostream>
#include <map>

#include "virtual_port_abstract.h"
#include "can_abstract.h"

#include <thread>

namespace vslave {

    class VirtualSlave {
    public:
        VirtualSlave(uint8_t id, canabs::CanAbstract& internal_can,
                     std::map<uint16_t, uint64_t>& const_efuse_list,
                     std::map<uint16_t, uint32_t>& delay_list) :
                            update_thread(&VirtualSlave::update_loop, this),
                            id(id),
                            internal_can(internal_can),
                            const_efuse_list(const_efuse_list),
                            delay_list(delay_list) {};
        ~VirtualSlave();

        void update_heartbeat(uint8_t id, uint8_t flag);
        void update_cable_name(uint8_t id, uint8_t flag, std::string name, uint16_t cable_id);
        void update(uint8_t id, uint64_t payload);
        void update_set_port_ack(uint8_t id, uint8_t flag);
        void update_efuse(uint64_t payload);

        bool set_power_supply(uint16_t id, vport::power_sel_t ps);
        bool set_efuse(uint16_t id, uint64_t efuse);
        bool set_device_name(uint16_t id, std::string name);
        bool set_umess(uint16_t id, bool umess);

        bool add_port(uint16_t id, std::shared_ptr<vport::VirtualPortAbstract> port);
        void set_clamp(bool c30, bool c30b, bool c30f);
        void clamp_sel_set_30b(uint16_t id, bool set);

        std::vector<vport::port_data_t> get_ports();
        bool get_port(uint16_t id, vport::port_data_t &port);

        void set_manual(bool status);
        bool get_subnets(uint16_t id, uint64_t &assign, uint64_t &available);
        bool is_ruko();
    private:
        void update();
        void update_loop();

        std::thread update_thread;

        const uint8_t id;
        canabs::CanAbstract& internal_can;
        std::map<uint16_t, uint64_t>& const_efuse_list;
        std::map<uint16_t, uint32_t>& delay_list;
        std::vector<std::shared_ptr<vport::VirtualPortAbstract>> port_vector;
    };
}
#endif /* VIRTUAL_SLAVE_H */

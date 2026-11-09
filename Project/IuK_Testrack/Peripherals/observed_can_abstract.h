#ifndef OBSERVED_CAN_ABSTRACT_H
#define OBSERVED_CAN_ABSTRACT_H

#include "virtual_slave.h"
#include <memory>
#include <linux/can.h>

namespace observedcan {

    class ObservedCanAbstract {
    private:
        std::vector<std::shared_ptr<vslave::VirtualSlave>> observers;
    public:
        void add_observer(std::shared_ptr<vslave::VirtualSlave> slave);
        void observers_update(struct canfd_frame frame);
        void observers_update_set_port_ack(uint8_t id, uint8_t mask);
        void observers_update_hb(struct canfd_frame frame);
        void observers_update_cable_name(uint8_t slave_id, uint8_t flag, std::string name, uint16_t cable_id);
        void observers_update_efuse(uint8_t *frame, uint8_t size);
    };
}
#endif /* OBSERVED_CAN_ABSTRACT_H */

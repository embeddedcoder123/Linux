#ifndef CAN_ABSTRACT_H
#define CAN_ABSTRACT_H

#include "virtual_slave.h"
#include <memory>
#include <linux/can.h>


namespace canabs {

    class CanAbstract {
    public:
        virtual void send_frame(uint16_t id, uint8_t msg_size, char *data) = 0;
        virtual bool set_port_data_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t *data) = 0;
    };
}
#endif /* CAN_ABSTRACT_H */

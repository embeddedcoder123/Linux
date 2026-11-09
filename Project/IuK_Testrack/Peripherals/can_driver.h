#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H

#include <iostream>
#include <linux/can.h>
#include <net/if.h>
#include <vector>

class CanDriver {
    const std::string can_name;
    const std::string bitrate;
    const std::string fd_bitrate;
    std::vector<struct can_filter> filters;

    struct sockaddr_can addr;
    struct ifreq ifr;
    int sock;

    volatile bool is_ready = true;

    std::string get_can_if_name(std::string spi);
    void setup_if();
    void setup_filters();

public:
    CanDriver(std::string spi, std::vector<struct can_filter> filters, std::string bitrate, std::string fd_bitrate = "");

    void send_frame(uint32_t id, uint8_t msg_size, char *data);
    void setup_socket();
    int get_socket_fd() const;
    bool recive_frame(struct canfd_frame &frame);
    bool recive_frame(struct can_frame &frame);
    bool is_fd();
    void reset();
};
#endif /* CAN_DRIVER_H */

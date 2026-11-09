#include "can_driver.h"

#include "../common/exec.h"
#include "can_error_parser.h"
#include <string.h>
#include <sys/ioctl.h>
#include <linux/can/raw.h>
#include <unistd.h>
// #include <memory>

#define EID_MASK 0x80000000
#define MAX_SID  0x7FF

std::string CanDriver::get_can_if_name(std::string spi){
    return common::exec("dmesg | grep " + spi + " | grep -o \"can[0-9]\" | tail -1 | tr -d \"\\n\"");
}

void CanDriver::setup_if() {
    if(fd_bitrate.empty()) {
        common::exec("ip link set "+can_name+" up type can restart-ms 100 bitrate "+bitrate);
    } else {
        common::exec("ip link set "+can_name+" up type can restart-ms 100 bitrate "+bitrate+" dbitrate "+fd_bitrate+" fd on");
    }
}

void CanDriver::setup_socket() {
    memset(&addr, 0, sizeof(addr));
    memset(&ifr, 0, sizeof(ifr));
    struct timeval send_timeout;
    send_timeout.tv_sec = 0;
    send_timeout.tv_usec = 10000;
    struct timeval recive_timeout;
    recive_timeout.tv_sec = 60;
    recive_timeout.tv_usec = 0;

    if ((sock = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0)
    {
        std::cout << __func__ << "Cannot create socket for can interface: " << can_name << std::endl;
        is_ready = false;
        return;
    }
    
    strcpy(ifr.ifr_name, can_name.c_str());
    if(ioctl(sock, SIOCGIFINDEX, &ifr) < 0) {
        std::cout << __func__ << "Cannot link socket to interface: " << can_name << std::endl;
        is_ready = false;
        return;

    }
    if (!fd_bitrate.empty()) {
        int enable_canfd = 1;
        if (setsockopt(sock, SOL_CAN_RAW, CAN_RAW_FD_FRAMES, &enable_canfd, sizeof(enable_canfd)))
        {
            std::cout << __func__ << "Cannot enable CAN FD support for can interface: " << can_name << std::endl;
        }
    }

    if (setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &send_timeout, sizeof(send_timeout)))
    {
        std::cout << __func__ << "Cannot set time out for sending messages: " << can_name << std::endl;
    }

    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &recive_timeout, sizeof(recive_timeout)))
    {
        std::cout << __func__ << "Cannot set time out for reciving messages: " << can_name << std::endl;
    }

    setup_filters();

    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        std::cout << __func__ << "Cannot bind socket to can interface: " << can_name << " error number: " << errno << " error message: " << strerror(errno) << std::endl;
        is_ready = false;
        return;
    }
    // std::cout << __func__ << "Can interface: " << can_name << " successfully initialized!" << std::endl;
}

void CanDriver::setup_filters() {
    if(!filters.empty()){
        struct can_filter *can_f = (struct can_filter *)malloc(sizeof(struct can_filter) * filters.size());
    
        int idx = 0;
        for(auto &elem : filters) {
            can_f[idx].can_id = elem.can_id;
            can_f[idx].can_mask = elem.can_mask;
            ++idx;
        }

        if (setsockopt(sock, SOL_CAN_RAW, CAN_RAW_FILTER, can_f, sizeof(struct can_filter) * filters.size())) {
            std::cout << __func__ << "Cannot set filters for CAN: " << can_name << " error number: " << errno << " error message: " << strerror(errno) << std::endl;
        }
        free(can_f); 
    }
    
    int error_filter = CAN_ERR_MASK;
    if (setsockopt(sock, SOL_CAN_RAW, CAN_RAW_ERR_FILTER, &error_filter, sizeof(error_filter))) {
        std::cout << __func__ << "Cannot set Error filters for CAN: " << can_name << " error number: " << errno << " error message: " << strerror(errno) << std::endl;
    }
}

void CanDriver::reset() {
    if(is_ready) {
        is_ready = false;
        sock = -1;
        std::cout << __func__ << " Reseting can interface: " << can_name << std::endl;
        close(sock);
        common::exec("ip link set "+can_name+" down");
        setup_if();
        sleep(1);
        setup_socket();
        is_ready = true;
        std::cout << __func__ << " || " << can_name << " has been restarted!" << std::endl;
    }
}

CanDriver::CanDriver(std::string spi, std::vector<struct can_filter> filters, std::string bitrate, std::string fd_bitrate) :
can_name(get_can_if_name(spi)), bitrate(bitrate), fd_bitrate(fd_bitrate), filters(filters) {
    reset();
}

void CanDriver::send_frame(uint32_t id, uint8_t msg_size, char *data) {
    if(is_ready) {
        if(id > MAX_SID) id |=EID_MASK;
        if(fd_bitrate.empty()) {
            struct can_frame frame;
            frame.can_id = id;
            frame.can_dlc = msg_size;
            memcpy(frame.data, data, msg_size);
            if(write(sock, &frame, CAN_MTU) != CAN_MTU) {
                std::cout << __func__ << " Cannot send frame to can interface: " << can_name << std::endl;
            };  
        } else {
            struct canfd_frame frame;
            frame.can_id = id;
            frame.len = msg_size;
            memcpy(frame.data, data, msg_size);
            if(write(sock, &frame, CANFD_MTU) != CANFD_MTU) {
                std::cout << __func__ << " Cannot send frame to can interface: " << can_name << std::endl;
            };
        }
    }
}

bool CanDriver::recive_frame(struct canfd_frame &frame) {
    return (recv(sock, &frame, CANFD_MTU, MSG_WAITALL) == CANFD_MTU) && !((CAN_ERR_FLAG & frame.can_id) && can_error::CanErrorParser::is_error(frame));
}
bool CanDriver::recive_frame(struct can_frame &frame) {
    return (recv(sock, &frame, CAN_MTU, MSG_WAITALL) == CAN_MTU) && !((CAN_ERR_FLAG & frame.can_id) && can_error::CanErrorParser::is_error(frame));
}

bool CanDriver::is_fd() {
    return !fd_bitrate.empty();
}

int  CanDriver::get_socket_fd() const{
    return sock;
}

#ifndef MCP2517FD_H
#define MCP2517FD_H

#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <thread>
#include <mutex>
#include <map>

#include "observed_can_abstract.h"
#include "can_abstract.h"
#include "can_driver.h"
#define SLAVE_INIT_ADDR 0x00
#define RASPI_ADDR      0x01
#define BROADCAST_ADDR  0x0f

#define MAX_SLAVE_CONTROLLERS 13 // 0x02-0x0e

using namespace std;

namespace mcp2517fd {

// 11-bit standard
// last four bits are always 0001 since the controller ID for this Pi is 0001.
enum class CAN_ID_TX_CMD {
    GET_PORT_DATA	=   0b00110100001,
    SET_PORT_DATA	=   0b00111000001, // 0x1C1
    GET_POWER_MODE	=   0b00111100001,
    SET_POWER_MODE	=   0b01000000001,
    GET_CLAMP_MODE	=   0b01000100001,
    HEARTBEAT           =   0b10100000001, // 0x501,
    EN_ECU_PORTS        =   0b00110000001,
    LOGON               =   0b10110100001, // 0x5A1
    SET_REMOTE_EN       =   0b10111000001, // 0x5C1



    // Broadcast: switch "parken, wohnen, fahren"
    SET_CLAMP_MODE	=   0b00001010001,

    // Get the general cable information from a port
    GET_ONE_W_READ_GENERAL = 0b11001000001
};

enum CAN_ID_RX_CMD {
    // 0b1010000xxxx <- 4 last bits identify which device
    ACK_SET_CLAMP_MODE      = 0x060,
    ACK_POWER_MODE          = 0x210,
    SEND_CLAMP_MODE         = 0x230,
    HEARTBEAT               = 0x500,
    ACK_LOGON               = 0x5B0,
    ACK_SET_REMOTE_EN       = 0x5D0,
    SEND_ONEW_READ_GENERAL  = 0x650,
    SEND_POWER_MODE         = 0x1F0,
    SEND_PORT_DATA          = 0x1B0,
    ACK_EN_ECU_PORTS        = 0x190,
    ACK_SET_PORT_DATA       = 0x1D0
};

enum ECU_PORT {
    ECU_PORT_1 = 0b00000001,
    ECU_PORT_2 = 0b00000010,
    ECU_PORT_3 = 0b00000100,
    ECU_PORT_4 = 0b00001000,
    ECU_PORT_5 = 0b00010000,
    ECU_PORT_6 = 0b00100000,
    ECU_PORT_7 = 0b01000000,
    ECU_PORT_8 = 0b10000000
};

typedef uint8_t CONTROLLER_ID;

struct can_slave_assignee
{
    int8_t   id;
    bool     assigned;
    uint64_t timestamp;
};

class MCP2517FD : public observedcan::ObservedCanAbstract, public canabs::CanAbstract {

    int interrupt_pin;
    int CS;
    int SID;

    bool initialized = false;
    bool daisy_chain_initialized = false;
    bool init_daisy_timer_sent = false;
    string CAN_IF = "";

    void restart_interface();
    bool socket_still_exists();

    void print_raw_msg(struct canfd_frame frame);

    //Parse methods
    void parse_set_port_data_ack(struct canfd_frame frame);
    void parse_set_clamp_mode_ack(struct canfd_frame frame);
    void parse_set_power_mode_ack(struct canfd_frame frame);
    void parse_can_frame(struct canfd_frame);
    void parse_heartbeat(struct canfd_frame frame);
    void parse_logon_ack(struct canfd_frame frame);
    void parse_send_onew_read_general(struct canfd_frame frame);

    bool validate_recipient(uint8_t recipient_id);
    bool validate_min_data_length(uint8_t len);
    bool validate_controller(uint8_t controller_id);
    bool validate_double_3bytes(struct canfd_frame & frame);
    bool receive_can_frame();
    bool send_can_frame(canid_t can_id, uint8_t msg_size, char * data);

    // can socket
    int s;
    struct sockaddr_can addr;
    struct ifreq ifr;
    struct canfd_frame frame;
    int enable_canfd = 1;
    CanDriver Ican_driver;
    std::vector<struct can_filter> filters;
    void mainloop();
    void heartbeat_loop();
    void hb_watchdog_loop();
    void set_timestamp(uint8_t can_id);
    void response_thread(uint8_t id);
    void send_heartbeat_broadcast();

    // Slave address space 0x02 - 0x0e
    can_slave_assignee can_slaves[MAX_SLAVE_CONTROLLERS] = {
	{.id = 0x02,.assigned = false,.timestamp = 0},
	{.id = 0x03,.assigned = false,.timestamp = 0},
	{.id = 0x04,.assigned = false,.timestamp = 0},
	{.id = 0x05,.assigned = false,.timestamp = 0},
	{.id = 0x06,.assigned = false,.timestamp = 0},
	{.id = 0x07,.assigned = false,.timestamp = 0},
	{.id = 0x08,.assigned = false,.timestamp = 0},
	{.id = 0x09,.assigned = false,.timestamp = 0},
	{.id = 0x10,.assigned = false,.timestamp = 0},
	{.id = 0x0a,.assigned = false,.timestamp = 0},
	{.id = 0x0b,.assigned = false,.timestamp = 0},
	{.id = 0x0c,.assigned = false,.timestamp = 0},
	{.id = 0x0d,.assigned = false,.timestamp = 0}
    };

    volatile std::pair<uint8_t, bool> response_data[MAX_SLAVE_CONTROLLERS+2] = {
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false),
        std::make_pair(0, false)
    };

    int8_t get_available_can_id();
    void set_can_id_assigned(int8_t id, bool assigned);

    bool is_can_socket_in_error_state();
    void error_recovery_loop();
    bool reset_can_driver(int epoll_fd);
    thread t1; // for mainloop
    thread t2; // for heartbeat loop
    thread t3; // for auto recovery loop
    thread t4; // for init clamps loop
    thread t5; // for heartbeat watchdog

    mutex send_frame_mutex;

    uint8_t _slaves_counter = 0;
    uint8_t _slaves_number = MAX_SLAVE_CONTROLLERS;

    MCP2517FD();
    ~MCP2517FD() = default;
    MCP2517FD(const MCP2517FD &) = delete;
    MCP2517FD & operator = (const MCP2517FD &) = delete;

public:
    static MCP2517FD& get_instance();

    // aliases functions
    bool get_can_cable_alias(const int16_t cable_id, string & alias);
    void set_can_cable_alias(const int16_t cable_id, const string alias);

    // general functions
    bool get_port_data_async(uint8_t dest_addr, uint8_t ecu_port_map);

    // 8-byte data array should be passed
    bool set_port_data_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t *data) override;

    // 8-byte data array should be passed
    bool set_clamp_mode_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t *data);

    // 8-byte data array should be passed
    bool set_power_mode_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t *data);

    // 8-byte data array should be passed
    bool set_online_mode_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t onoff_mask);

    bool send_can_frame(canid_t can_id, string data);

    void send_frame(uint16_t id, uint8_t msg_size, char *data);
};

} // namespace

#endif // MCP2517FD_H

#ifndef MCP2517FD_EXT_H
#define MCP2517FD_EXT_H

#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <thread>
#include <mutex>
#include <map>
#include <typeinfo>

#include "ioexpanderlogic.h"
#include "peripherals.h"
#include "MCP2517FD.h"
#include "KLINE.h"

#include "observed_can_abstract.h"
#include "can_driver.h"

using namespace peripherals;
using namespace ioexpanderlogic;
using namespace mcp2517fd;
using namespace std;

namespace peripherals_core {
    enum Clamp : short;
    class Peripherals;
}

using namespace peripherals_core;

#define NMB_EXT_CANS 4

#define CAN0_SPI "spi0.0"
#define CAN1_SPI "spi0.1"
#define CAN2_SPI "spi3.0"
#define CAN3_SPI "spi3.1"

#define EFUSE_SIGNAL_ARRAY_SIZE 8

namespace mcp2517fd_ext {

class TpRespParser {
    bool isPositive;
    bool isUpdated;
    uint8_t value;

public:
    TpRespParser() { this->reset(); }
    void update(struct can_frame frame);
    void reset() { this->isUpdated = false; }
    bool is_updated() { return this->isUpdated; }
    bool is_positive() { return this->isPositive; }
    uint8_t get_value() { return this->value; }
};

class MCP2517FD_EXT : public observedcan::ObservedCanAbstract {
    IoExpanderLogic& ioexp_controller_instance;
    kline::KLINE& kline_controller_instance;

    int interrupt_pin[NMB_EXT_CANS];
    int CS[NMB_EXT_CANS];
    string CAN_SPI[NMB_EXT_CANS] = {CAN0_SPI, CAN1_SPI, CAN2_SPI, CAN3_SPI};

    map<uint8_t, pair<uint8_t, tuple<string, string, string>>> pwfMap;
    tuple<string, string, string> get_pwf_led(const uint8_t code);
    int get_pwf_state(const uint8_t value);
    uint8_t get_pwf_code(const uint8_t state);

    mutex stdout_mutex;
    void print_raw_msg(struct canfd_frame frame, uint8_t dev);
    void print_raw_msg(struct can_frame frame, uint8_t dev);

    //Parse methods
    void parse_can_frame(struct canfd_frame, uint8_t dev);
    void parse_can_frame(struct can_frame, uint8_t dev);

    bool send_can_frame(canid_t can_id, uint8_t msg_size, char * data, uint8_t dev);

    void parse_pwf_message(struct can_frame frame);
    void parse_network_management_message(struct can_frame frame);
    void send_sst_pulse();
    void send_3_sst_pulses();
    void start_stop_flow();
    bool pwf_dropdown_flow(uint8_t code);

    enum
    {
        ST_DRVG_RDI_DRV_DEFAULT = 1,     // default
        ST_DRVG_RDI_DRV_DRIVING_MODE = 2 // while in or going to change to “driving mode” )
    };

    char current_pwf_drive_payload_in_use = ST_DRVG_RDI_DRV_DEFAULT;

    // PWF
    uint8_t pwfcode = 0;
    uint8_t pwfcode_target;
    bool was_update;
    bool stopped_pwf_receiving = true;
    bool request_pwf_drive = false;
    uint8_t request_pwf_count = 0;
    mutex pwfmutex;
    bool is_pwf_running = false;

    uint8_t pwf_repeat_holder = 0;
    const uint8_t pwf_repeat_holder_interval_mask = 0x07;
    TpRespParser pwf_ediabas_resp;

    void pwf_sleep(int code);

    void pwf_general_change(int code);
    void pwf_state_machine(int code);
    void pwf_driving(int code);
    void pwf_thread(int code);
    bool pwf_send_request(int code, uint8_t repeats);
    void pwf_override_eds_state();
    void parse_vehicle_state_message(struct can_frame frame);

    // can socket
    vector<CanDriver> can_vector;
    bool can_is_fd[NMB_EXT_CANS] = {false, false, false, true};
    void send_ediabas(int code);

    thread th_mainloop; // for mainloop CAN0

    thread check_pwf_alive;
    thread request_drive_thread;

    void request_pwf_drive_loop();
    uint64_t last_nm_timestamp = 0;
    uint64_t last_efuse_timestamp = 0;

    // Utils
    bool validate_hex_string(const string & str);
    bool convert_hex_code_to_number(const string & hexcode, uint8_t *output_bytes);
    bool has_signal_changed(uint8_t * data);
    void update_signal_value(uint8_t * data);
    void convert_signal(struct can_frame frame, uint8_t * buffer);
    uint8_t efuse_signal_current_value[EFUSE_SIGNAL_ARRAY_SIZE];
    bool is_sleeping = false;

    MCP2517FD_EXT();
    ~MCP2517FD_EXT() = default;
    MCP2517FD_EXT(const MCP2517FD_EXT &) = delete;
    MCP2517FD_EXT & operator = (const MCP2517FD_EXT &) = delete;

public:

    static MCP2517FD_EXT& get_instance();

    // general functions
    void mainloop();
    void start_stop_launcher();
    bool set_pwf_flow_launcher(uint8_t code);
    uint8_t get_pwf();
    bool get_pwf_aliveStatus();
    string get_pwf_name();
    string get_pwf_led();

    bool is_can_dev_fd(uint8_t dev);

    bool send_can_frame(canid_t can_id, string data, uint8_t dev);
    void pwf_alive();
    void set_sleep(bool state);
    void reset_pwf();
    bool reset_can_driver(uint8_t dev, int epoll_fd);
};

} // namespace

#endif // MCP2517FD_EXT_H

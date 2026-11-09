#ifndef PERIPHERALS_H
#define PERIPHERALS_H

#include "gen-cpp/peripherals_types.h"
#include "config_reader.h"
#include "MCP2517FD.h"
#include "MCP2517FD_EXT.h"
#include "testbench_controller.h"
#include "../common/file_driver.h"

#include <string>
#include <sstream>
#include <thread>
#include <map>
#include <set>
#include <mutex>

#include <string.h>  /* String function definitions */
#include <unistd.h>  /* UNIX standard function definitions */
#include <fcntl.h>   /* File control definitions */
#include <errno.h>   /* Error number definitions */
#include <termios.h> /* POSIX terminal control definitions */

namespace mcp2517fd {
    class MCP2517FD;
}

namespace mcp2517fd_ext {
    class MCP2517FD_EXT;
}

namespace testbench_controller {
    class TestbenchController;
}

using namespace std;
using namespace mcp2517fd;
using namespace mcp2517fd_ext;
using namespace ioexpanderlogic;
using namespace ::testbench_controller;
using namespace ::peripherals;

namespace peripherals_core {

    enum Clamp : short { clamp30, clamp30b, clamp30f };

    class Peripherals {
        static const string PWF_OFF;
        static const string PWF_RED;
        static const string PWF_YELLOW;
        static const string PWF_GREEN;

        static const string JSON_PWF_PARKEN;
        static const string JSON_PWF_WOHNEN;
        static const string JSON_PWF_FAHREN;

        static const string JSON_PWF_CODE;
        static const string JSON_PWF_ALIVE;
        static const string JSON_PWF_NAME;
        static const string JSON_clamp30;

        ClampMode::type clamp_mode;

        FileDriver can_names_file;
        FileDriver can_schedules_file;

        vector<string> can_names;
        vector<pair<CAN_Device::type,CAN_Message>> schedules;
        bool message_id_exists(CAN_Device::type dev, int32_t idx);
        int32_t generate_unused_msg_index(CAN_Device::type dev);

        mutex msg_thread_launcher_mutex;
        set<pair<CAN_Device::type,int32_t>> msg_sender_tasks;

        IoExpanderLogic& ioexp_controller_instance;
        TestbenchController& testbench_controller_instance;
        MCP2517FD& can_controller_instance;
        MCP2517FD_EXT& ext_can_controller_instance;

        bool isSp25;

        mutex names_mutex;
        mutex schedules_mutex;

        void save_names();
        bool validate_message(CAN_Device::type dev, CAN_Message & msg, string & remarks);
        void save_schedules();

        void create_dir(string dir);

        Peripherals();
        ~Peripherals() = default;
        Peripherals(const Peripherals &) = delete;
        Peripherals & operator = (const Peripherals &) = delete;

    public:
        static Peripherals& get_instance();

        void restore_settings();
        void save_settings();
        void reset_settings();

        bool is_ruko();

        // SST
        void press_startstop();

        // PWF Dropdown
        bool set_pwf(int8_t code);
        string get_pwf();
        string get_pwf_code();

        // CAN
        void set_can_name(const CAN_Device::type dev, const std::string& name);
        string get_can_name(const CAN_Device::type dev);
        void get_can_messages(std::vector<CAN_Message> & _return, CAN_Device::type dev);
        CAN_Message get_can_message(const CAN_Device::type dev, const int32_t message_id);
        bool set_can_message(const CAN_Device::type dev, CAN_Message msg, string & remarks);
        bool start_cyclic_sending(const CAN_Device::type dev, const int32_t message_id);
        void stop_cyclic_sending(const CAN_Device::type dev, const int32_t message_id);
        void delete_can_message(const CAN_Device::type dev, const int32_t message_id);

        void message_sender(CAN_Message msg, CAN_Device::type dev);
        int32_t still_running(CAN_Device::type dev, const int32_t message_id);

        int get_counter_nibble(const string & msg);
        char get_ascii_nibble(int z);

        void set_clamp30(const bool state);
        void set_clamp30b(const bool state);
        void set_clamp30f(const bool state);
        void set_all_clamps(const bool state);

        bool get_clamp30();
        bool get_clamp30b();
        bool get_clamp30f();

        bool send_can_frame(canid_t can_id, string data);

        // Clamps
        ClampMode::type get_clamp_mode();
        void set_clamp_mode(const ClampMode::type cm);

        void trigger_button(uint8_t id);
    };
}

#endif // PERIPHERALS_H

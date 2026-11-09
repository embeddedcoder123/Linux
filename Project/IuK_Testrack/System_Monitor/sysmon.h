#ifndef SYSMON_H
#define SYSMON_H

#include <string>
#include <thread>
#include <vector>
#include <map>
#include <memory>
#include <mutex>

#include "gen-cpp/sysmon_types.h"
#include "config_utils.h"

#include "../include/json/json.hpp"

using json = nlohmann::json;

using namespace std;
using namespace config_utils;

namespace sysmon
{
    class Sysmon
    {
        vector<string> cameras;
        mutex sys_config_mutex;

        bool is_ip_address(string& ipaddr);
        bool is_digit(char& c);
        void set_date();
        void mainloop();
        void check_can_devices();
        int32_t get_error_count(const string &);
        void disk_space_check();
        void probe_cameras();
        void replace_all(std::string& str, const std::string& from, const std::string& to);
        void check_eth1();

        json get_file_data();

        void sys_info();
        void parse_throttled_value(uint32_t value);

        int32_t can0errors_count = 0;
        int32_t can0errors_rx_count = 0;
        int32_t can0errors_tx_count = 0;

        int32_t can1errors_count = 0;
        int32_t can1errors_rx_count = 0;
        int32_t can1errors_tx_count = 0;

        int32_t can2errors_count = 0;
        int32_t can2errors_rx_count = 0;
        int32_t can2errors_tx_count = 0;

        int32_t can3errors_count = 0;
        int32_t can3errors_rx_count = 0;
        int32_t can3errors_tx_count = 0;

        int32_t can4errors_count = 0;
        int32_t can4errors_rx_count = 0;
        int32_t can4errors_tx_count = 0;

        thread t0;

        shared_ptr<Config_Utils> config;

        thread sys_info_thread;
        
        Sysmon();
        ~Sysmon() = default;
        Sysmon(const Sysmon &) = delete;
        Sysmon& operator = (const Sysmon&) = delete;

    public:
        static Sysmon& get_instance();
        void reboot();
        void shutdown();
        void factory_reset();
        string get_system_info_json();
        bool import_config(string xml, string & parsing_error);
        string export_config();
        string get_custom_text();
        responseType put_custom_text(string newText);
    };
}

#endif // SYSMON_H

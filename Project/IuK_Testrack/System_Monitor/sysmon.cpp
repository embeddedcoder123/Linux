#include <iostream>
#include <fstream>
#include "../../common/peripherals_driver.h"

#include <stdlib.h>
#include <experimental/filesystem>
#include <memory>
#include <algorithm>
#include <sstream>
#include <thread>
#include "exec.h"
#include "sysmon.h"
// #include <bitset>
#include <iomanip>

#include "../include/json/json.hpp"
#include "../common/services_ports.h"

using namespace std;
using namespace common;

namespace fs = std::experimental::filesystem;
using json = nlohmann::json;

#define SYS_INFO_FILE_NAME "/IuK/sysinfo.json"
#define SYSTEM_VERSION "3.1.1"
#define MAX_DISK_THRESHOLD 95
#define DEFAULT_CUSTOM_TEXT "-BMW Custom Text-"


#define THROTTLED_MASK_BIT0 0x00000001
#define THROTTLED_INFO_BIT0 "Under-voltage"
#define THROTTLED_MASK_BIT1 0x00000002
#define THROTTLED_INFO_BIT1 "ARM frequency capped"
#define THROTTLED_MASK_BIT2 0x00000004
#define THROTTLED_INFO_BIT2 "Currently throttled"
#define THROTTLED_MASK_BIT3 0x00000008
#define THROTTLED_INFO_BIT3 "Soft temperature limit active"
#define THROTTLED_MASK_BIT16 0x00010000
#define THROTTLED_INFO_BIT16 "Under-voltage has occurred"
#define THROTTLED_MASK_BIT17 0x00020000
#define THROTTLED_INFO_BIT17 "Frequency capping has occurred"
#define THROTTLED_MASK_BIT18 0x00040000
#define THROTTLED_INFO_BIT18 "Throttling has occurred"
#define THROTTLED_MASK_BIT19 0x00080000
#define THROTTLED_INFO_BIT19 "Soft temperature limit has occurred"

/* Define it only for debug, it should be not defined for production. */
//#define DEBUG_SYS

namespace smjk {
    const static string CUSTOM_TEXT = "customText";
    const static string NAME = "name";
    const static string VALUE = "value";
    const static string VISIBLE = "visible";
    const static string VECTOR = "vector";
}

namespace response {
    namespace error {
        const static string ERROR = "error";
        const static string DETAILS = "details";
    }
}

namespace sysmon
{
    Sysmon& Sysmon::get_instance()
    {
        static Sysmon instance;
        return instance;
    }

    Sysmon::Sysmon() : t0(&Sysmon::mainloop, this), config(new Config_Utils()), sys_info_thread(&Sysmon::sys_info, this)
    {
        check_eth1();
        set_date();
        probe_cameras();
        cout<< "IuK microservices version " << SYSTEM_VERSION << endl;
    }

    void Sysmon::check_eth1() {
        cout << "[SYSMON] Checking eth1 firmware!" << endl;
        string cmd = "i2cdetect -y 11 | grep \" 45 \" | grep -Eo \"45\" | tr -d \"\\n\"";
        string res = exec(cmd);
        if("45" == res) {
            cout << "[SYSMON] Checking eth1 firmware version!" << endl;
            cmd = "ethtool -d eth1 | grep HW_CFG | grep -Eo \"0x[0-9a-fA-F]+\" | tr -d \"\\n\"";
            res = exec(cmd);
            if("0x00300010" == res){
                cout << "[SYSMON] Uploading eth1 firmware!" << endl;
                cmd = "ethtool -E eth1 magic 0x78F3 offset 0 length 512 < /IuK/bin/OTP_default_dump.bin";
                res = exec(cmd);
                cmd = "cp -R /IuK/bin/announcement/reboot.html /IuK/bin/web/announcement.html";
                res = exec(cmd);
            } else{
                cout << "[SYSMON] Eth1 firmware has already been updated!" << endl;
            }
        } else {
            cout << "[SYSMON] Checking aborted, there is no second expander!" << endl;
        }
    }

    bool Sysmon::import_config(string xml, string & parsing_error)
    {
        return config->import_config(xml, parsing_error);
    }

    string Sysmon::export_config()
    {
        return config->export_config();
    }

    void Sysmon::replace_all(std::string& str, const std::string& from, const std::string& to)
    {
        if(from.empty())
            return;

        size_t start_pos = 0;

        while((start_pos = str.find(from, start_pos)) != std::string::npos)
        {
            str.replace(start_pos, from.length(), to);
            start_pos += to.length(); // In case 'to' contains 'from', like replacing 'x' with 'yx'
        }
    }

    void Sysmon::probe_cameras()
    {
        string url_cam0 = "http://<this_host>:5000/live/0";
        string url_cam1 = "http://<this_host>:5000/live/1";
        cameras.push_back(url_cam0);
        cameras.push_back(url_cam1);
    }

    int32_t Sysmon::get_error_count(const string & cmd)
    {
        int32_t error_count = 0;
        try {
            string cmd_res = exec(cmd);
            error_count = stoi(cmd_res);
        } catch(...) {
            error_count = -1;
        }
        return error_count;
    }


    void Sysmon::check_can_devices()
    {
        can0errors_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi0.0/can/stats/int_system_error");
        can0errors_rx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi0.0/can/stats/int_system_error_rx");
        can0errors_tx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi0.0/can/stats/int_system_error_tx");

        can1errors_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi0.1/can/stats/int_system_error");
        can1errors_rx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi0.1/can/stats/int_system_error_rx");
        can1errors_tx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi0.1/can/stats/int_system_error_tx");

        can2errors_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi1.2/can/stats/int_system_error");
        can2errors_rx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi1.2/can/stats/int_system_error_rx");
        can2errors_tx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi1.2/can/stats/int_system_error_tx");

        can3errors_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi3.0/can/stats/int_system_error");
        can3errors_rx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi3.0/can/stats/int_system_error_rx");
        can3errors_tx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi3.0/can/stats/int_system_error_tx");

        can4errors_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi3.1/can/stats/int_system_error");
        can4errors_rx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi3.1/can/stats/int_system_error_rx");
        can4errors_tx_count = get_error_count("sudo cat /sys/kernel/debug/mcp25xxfd-spi3.1/can/stats/int_system_error_tx");

        if (can0errors_count || can0errors_rx_count || can0errors_tx_count
           || can1errors_count || can1errors_rx_count || can1errors_tx_count
           || can2errors_count || can2errors_rx_count || can2errors_tx_count
           || can3errors_count || can3errors_rx_count || can3errors_tx_count
           || can4errors_count || can4errors_rx_count || can4errors_tx_count) {

            cout << "[ CAN DRIVER MONITORING SUMMARY ]" << endl;
            cout << "[ ----------------------------- ]" << endl;
            cout << "   CAN0 (SPI0.0)" << endl;
            cout << "   - SYSTEM ERRORS: " << can0errors_count << endl;
            cout << "   - SYSTEM ERRORS RX: " << can0errors_rx_count << endl;
            cout << "   - SYSTEM ERRORS TX: " << can0errors_tx_count << endl;
            cout << "   CAN1 (SPI0.1)" << endl;
            cout << "   - SYSTEM ERRORS: " << can1errors_count << endl;
            cout << "   - SYSTEM ERRORS RX: " << can1errors_rx_count << endl;
            cout << "   - SYSTEM ERRORS TX: " << can1errors_tx_count << endl;
            cout << "   CAN2 (SPI1.2)" << endl;
            cout << "   - SYSTEM ERRORS: " << can2errors_count << endl;
            cout << "   - SYSTEM ERRORS RX: " << can2errors_rx_count << endl;
            cout << "   - SYSTEM ERRORS TX: " << can2errors_tx_count << endl;
            cout << "   CAN3 (SPI3.0)" << endl;
            cout << "   - SYSTEM ERRORS: " << can3errors_count << endl;
            cout << "   - SYSTEM ERRORS RX: " << can3errors_rx_count << endl;
            cout << "   - SYSTEM ERRORS TX: " << can3errors_tx_count << endl;
            cout << "   CAN4 (SPI3.1)" << endl;
            cout << "   - SYSTEM ERRORS: " << can4errors_count << endl;
            cout << "   - SYSTEM ERRORS RX: " << can4errors_rx_count << endl;
            cout << "   - SYSTEM ERRORS TX: " << can4errors_tx_count << endl;
            cout << "[ ----------------------------- ]" << endl;
        }

    }

    void Sysmon::mainloop()
    {
        sleep(5);

        while(1)
        {
            disk_space_check();
            //check_can_devices();
            sleep(30);
        }
    }

    void Sysmon::disk_space_check()
    {
        // Example output of command
        // "/dev/root       14700464 10200096   3867924  73% /"

        string cmd = "df | grep /dev/root";
        string cmd_out = exec(cmd);
        string disk_usage_percentage = "";

        try {
            size_t p1 = cmd_out.find_first_of("%");
            if (p1 != string::npos) {
                if (p1 - 3 > 0) {
                    disk_usage_percentage = cmd_out.substr(p1-3,3);
                    int32_t usage = stoi(disk_usage_percentage);
// #ifdef DEBUG_SYS
                    cout << "[SYSMON] Current disk usage: " << usage << "%" << endl;
// #endif // DEBUG_SYS
                    if (usage > MAX_DISK_THRESHOLD) {
#ifdef DEBUG_SYS
                        cout << "[SYSMON] Erasing logs..." << endl;
#endif // DEBUG_SYS
                        exec("logrotate -f /etc/logrotate.conf");
                        cout << "[SYSMON] Erasing logs..." << endl;
                        exec("rm -rf /var/log/*.gz");
                        exec("rm -rf /var/log/*.[1-9]");
                        exec("rm -rf /var/log/*-[0-9]*");
                        exec("rm -rf /var/log/*.bak");
                    }
                }
            } else {
#ifdef DEBUG_SYS
                cout << "[SYSMON] Couldn't probe disk usage!" << endl;
#endif // DEBUG_SYS
            }
        }
        catch(...)
        {
#ifdef DEBUG_SYS
            cout << "[SYSMON] Couldn't probe disk usage!" << endl;
#endif // DEBUG_SYS
        }
    }

    void Sysmon::set_date()
    {
        string cmd = "wget -qSO- --max-redirect=0 google.com 2>&1 | grep Date: | cut -d' ' -f5-8";
        string cmd_out = exec(cmd);
        cmd = "date -s \""+cmd_out+"\"";
        cout << exec(cmd.c_str());
    }

    void Sysmon::shutdown()
    {
        thread t([]() {
            this_thread::sleep_for(chrono::milliseconds(3000));
            cout << "Shutting down..." << endl;
            cout << exec("init 0") << endl;
        });
        t.detach();
    }

    void Sysmon::reboot()
    {
        thread t([]() {
            this_thread::sleep_for(chrono::milliseconds(3000));
            cout << "Restarting..." << endl;
            cout << exec("init 6") << endl;
        });
        t.detach();
    }

    void Sysmon::factory_reset() {
        exec("rm /IuK/*.json");
        //exec("rm -r /IuK/sp*"); This previous approach would delete can_names.json, efuse_codes.json. And these files will come as factory defaults.
        exec("rm /IuK/sp21/can_schedules.json");
        exec("rm /IuK/sp21/ioexp_states.json");
        exec("rm /IuK/sp21/portnames.json");

        exec("rm /IuK/sp25/can_schedules.json");
        exec("rm /IuK/sp25/ioexp_states.json");
        exec("rm /IuK/sp25/portnames.json");

        exec("rm /IuK/sp25/efuse_codes_user.json");
        reboot();
    }

    bool Sysmon::is_digit(char& c) {
        if (c >= '0' && c <= '9') {
            return true;
        } else {
            return false;
        }
    }

    bool Sysmon::is_ip_address(string& ipaddr)
    {
        vector<string> quads;
        stringstream ss(ipaddr);
        string temp;
        while(getline(ss, temp, '.')) {
            quads.push_back(temp);
        }
//       const auto quads = string::split(ipaddr, '.');

        if (quads.size() != 4)
            return false;

        for (int i=0; i < 4; i++)
        {
            string quad = quads[i];

            for (unsigned int j=0; j < quad.length(); j++)
                if (!is_digit(quad[j]))
                    return false;

            int quad_nmb = atoi(quad.c_str());

            if (quad_nmb < 0 || quad_nmb > 255)
                return false;
        }
        return true;
    }

    string Sysmon::get_system_info_json()
    {
        json result = json::array();
        try {
            json configJson = get_file_data();

            // System info itself
            json platformInfo;
            platformInfo[smjk::NAME] = "OS";
            platformInfo[smjk::VALUE] = exec("uname -rsmn");
            result.push_back(platformInfo);

            // Compute Module
            json cmModel;
            cmModel[smjk::NAME] = "Controller";
            cmModel[smjk::VALUE] = exec("cat /proc/cpuinfo | awk '/Model/{for(i=5;i<=NF;i++) printf $i \" \"}'");
            result.push_back(cmModel);

            // Compute Module's detailing
            string flash_mem = exec("df -h | awk '/root/{print $2}'");
            string ram_mem = exec("free -h | awk '/Mem:/{print $2}'");
            string wlan = exec("ip addr sh | awk '/wlan0/{getline; print $2}'");
            if (wlan.size() < 1) {
                wlan = "no WLAN";
            } else {
                wlan = "WLAN";
            }

            json cmInfo;
            cmInfo[smjk::NAME] = "Specs";
            cmInfo[smjk::VALUE] = flash_mem+"/ "+ram_mem+"/ "+wlan;
            result.push_back(cmInfo);

            // MAC ADDRESS
            string mac = exec("cat /sys/class/net/eth0/address | tr -d \"\\n\"");
            json macInfo;
            macInfo[smjk::NAME] = "MAC Address (eth0)";
            macInfo[smjk::VALUE] = (mac.length() > 0) ? mac : "N/A";
            result.push_back(macInfo);

            // IP
            string ip = exec("hostname -I | awk '{print $1}' | tr -d \"\\n\"");
            json ipInfo;
            ipInfo[smjk::NAME] = "IP";
            ipInfo[smjk::VALUE] = is_ip_address(ip) ? ip : "N/A";
            result.push_back(ipInfo);

            // CAMERAS
            for (uint8_t z = 0; z < cameras.size(); ++z)
            {
                json cameraInfo;
                cameraInfo[smjk::NAME] = "cam #" + to_string(z);
                cameraInfo[smjk::VALUE] = cameras[z];
                result.push_back(cameraInfo);
            }

            for(auto &elem : configJson.value(smjk::VECTOR, json::array()))
            {
                if (elem[smjk::VISIBLE].get<bool>() == true)
                {
                    json configElem;
                    configElem[smjk::NAME] = elem.value<string>(smjk::NAME, "N/A");
                    configElem[smjk::VALUE] = elem.value<string>(smjk::VALUE, "N/A");
                    result.push_back(configElem);
                }
            }

            // Release
            json versionInfo;
            versionInfo[smjk::NAME] = "IuK Micro Services Release";
            versionInfo[smjk::VALUE] = SYSTEM_VERSION;
            result.push_back(versionInfo);

        } catch(exception &e){
            cout << "Exception: " << e.what() << endl;
        }
        return result.dump(4);
    }

    string Sysmon::get_custom_text(){
        //json result;
        //result[smjk::CUSTOM_TEXT] = get_file_data().value<string>(smjk::CUSTOM_TEXT, DEFAULT_CUSTOM_TEXT);
	//    return result.dump(4);
	return get_file_data().value<string>(smjk::CUSTOM_TEXT, DEFAULT_CUSTOM_TEXT);
    }

    responseType Sysmon::put_custom_text(string newText){
        responseType result;
        json resultJson;
        ifstream ifs(SYS_INFO_FILE_NAME);
        if(ifs.is_open()){
            ifs >> resultJson;
            ifs.close();
            resultJson[smjk::CUSTOM_TEXT] = newText.empty() ? DEFAULT_CUSTOM_TEXT : newText;
            lock_guard<mutex> lock(sys_config_mutex);
            ofstream ofile(SYS_INFO_FILE_NAME);
            if(ofile.is_open()) {
                ofile << resultJson.dump(4) << endl;
                ofile.close();
                result.statusCode = 200;
                result.payload = resultJson[smjk::CUSTOM_TEXT];
            }else{
                result.statusCode = 404;
                result.payload = "Cannot open system configuration file!";
            }
        }else{
            result.statusCode = 404;
            result.payload = "Cannot open system configuration file!";
        }
        return result;
    }

    json Sysmon::get_file_data() {
        json result_json;
        try {
            ifstream ifs(SYS_INFO_FILE_NAME);
            if(ifs.good()){
                ifs >> result_json;
                ifs.close();
            }else{
                lock_guard<mutex> lock(sys_config_mutex);
                result_json[smjk::VECTOR] = json::array();
                result_json[smjk::CUSTOM_TEXT] = DEFAULT_CUSTOM_TEXT;
                json elem;
                elem[smjk::NAME] = "Auto eCall Crash Code";
                elem[smjk::VALUE] = "A35C801528FCD5C455555589011E0AC040B00AC0040A28C085";
                elem[smjk::VISIBLE] = true;
                result_json[smjk::VECTOR].push_back(elem);
                ofstream ofile(SYS_INFO_FILE_NAME);
                ofile << result_json.dump(4) << endl; // 4 means pretty printing with 4 spaces to indent
                ofile.close();
            }
        } catch(exception &e){
            cout << "Exception occured while reading System Monitor configuration file, reason: " << e.what() << endl;
            cout << "Removing syslog file because of corrupted content." << endl;
            string com = "rm " + string(SYS_INFO_FILE_NAME);
            exec(com.c_str());
        }
        return result_json;
    }

    void Sysmon::sys_info() {
        cout << exec("last -x | grep reboot -A1") << endl;

        uint32_t sys_error_flag = 0;
        string res = exec("vcgencmd get_throttled | grep -o \"0x[0-9a-fA-F]*\" | tr -d \"\\n\"");
        cout << "vcgencmd get_throttled = " << res << endl;
        while(true) {
            res = exec("vcgencmd get_throttled | grep -o \"0x[0-9a-fA-F]*\" | tr -d \"\\n\"");
            try {
                sys_error_flag = std::stoi(res, nullptr, 16);
            } catch (...) {
                sys_error_flag = 0;
            }
            if (sys_error_flag) {
                cout << "Performance incident was detected: 0x" << setfill('0')  << setw(sizeof(uint32_t)*2) << hex << sys_error_flag  << dec << endl;
                parse_throttled_value(sys_error_flag);
            }
            sleep(30);
        }

    }

    void Sysmon::parse_throttled_value(uint32_t value){
        if(value & THROTTLED_MASK_BIT0) {
            cout << THROTTLED_INFO_BIT0 << endl;
        }
        if(value & THROTTLED_MASK_BIT1) {
            cout << THROTTLED_INFO_BIT1 << endl;
        }
        if(value & THROTTLED_MASK_BIT2) {
            cout << THROTTLED_INFO_BIT2 << endl;
        }
        if(value & THROTTLED_MASK_BIT3) {
            cout << THROTTLED_INFO_BIT3 << endl;
        }
        if(value & THROTTLED_MASK_BIT16) {
            cout << THROTTLED_INFO_BIT16 << endl;
        }
        if(value & THROTTLED_MASK_BIT17) {
            cout << THROTTLED_INFO_BIT17 << endl;
        }
        if(value & THROTTLED_MASK_BIT18) {
            cout << THROTTLED_INFO_BIT18 << endl;
        }
        if(value & THROTTLED_MASK_BIT19) {
            cout << THROTTLED_INFO_BIT19 << endl;
        }
    }
}

#include <iostream>
#include <mutex>
#include <string>
#include <bitset>
#include <iomanip>
#include <regex>

#include "../../include/json/json.hpp"
#include "../../common/services_ports.h"

#include "gen-cpp/PeripheralsService.h"
#include "gen-cpp/peripherals_types.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>

#include <thread>

#include "virtual_port_standard_bcp.h"
#include "virtual_port_display_bcp.h"
#include "virtual_port_display_main_bcp.h"

#include "testbench_controller.h"

using namespace ::peripherals;
using json = nlohmann::json;
using namespace std;

#define NMB_OF_GPIOS     7
#define DISPLAY_MULTI_ID 9
#define DISPLAY_1_ID     26

#ifndef IO_EXPANDER_0
#define IO_EXPANDER_0 0
#endif // IO_EXPANDER_0

#ifndef IO_EXPANDER_1
#define IO_EXPANDER_1 1
#endif // IO_EXPANDER_1

#define DEBUG_TB

namespace testbench_controller {

namespace ppname {
    const static string S_ID = "slave_id";
    const static string P_ID = "port_idx";
    const static string NAME = "name";
    const static string D_NAME = "device_name";
    const static string PS_ID = "ps_id";
    const static string UM_STATUS = "uMessStatus";
}

    template<typename T>
    T get_json_value(json object, string key, T def) {
        try {
            def = object.value<T>(key, def);
        }catch(exception &e){
            cout << "Exception: " << e.what() << endl;
        }
        return def;
    }

    TestbenchController& TestbenchController::get_instance()
    {
        static TestbenchController instance;
        return instance;
    }

    string TestbenchController::get_updated_port(uint16_t id)
    {
        bool result = false;
        vport::port_data_t port;
        json portJson;
        for(auto slave : slaves) {
            result |= slave->get_port(id, port);
            if(result){
                break;
            }
        }
        if(result) {
            portJson[pin::ID] = port.id;
            portJson[pin::PS_ID] = (int)port.power_supply;
            portJson[pin::DEVICE_NAME] = port.device_name;
            stringstream stream;
            stream << setfill ('0') << setw(sizeof(uint64_t)*2-1) << hex << port.efuse;
            portJson[pin::EFUSE] = stream.str();
            portJson[pin::CLAMP_SELECTION] = port.clamp_selection;
            portJson[pin::UMESS_STATUS] = port.umess;
        }
        return portJson.dump(4);
    }

    ClampMode::type TestbenchController::get_clamps_mode()
    {
        return Peripherals::get_instance().get_clamp_mode();
    }

    string TestbenchController::check_update_content(json data) {
        string result = "";
        try {
            for (auto &item : data.items()) {
                if( item.key() == pin::PS_ID) {
                    if( (item.value().type() != json::value_t::number_integer)
                        && (item.value().type() != json::value_t::number_unsigned)) {
                        result = "Invalid value of item: " + item.key();
                        break;
                    }
                    int value = item.value();
                    if( (value < -1) || (value > 4 )){
                        result = "Item value out of range: " + item.key();
                        break;
                    }
                } else if ( item.key() == pin::DEVICE_NAME) {
                    if( item.value().type() != json::value_t::string) {
                        result = "Invalid value of item: " + item.key();
                        break;
                    }
                } else if ( item.key() == pin::EFUSE) {
                    regex reg("[0-9a-fA-F]{15}");
                    if (!is_sp25()
                            || (item.value().type() != json::value_t::string)
                            || !regex_match(string(item.value()).c_str(), reg)) {
                        result = "Invalid value of item: " + item.key();
                        break;
                    }
                } else if (item.key() == pin::UMESS_STATUS) {
                    if (item.value().type() != json::value_t::boolean) {
                        result = "Invalid value of item: " + item.key();
                        break;
                    }
                } else if(item.key() == pin::CLAMP_SELECTION) {
                    if ((item.value().type() != json::value_t::string) 
                        || !((string(item.value()) == "30") 
                            ||(string(item.value()) == "30b"))) {
                        result = "Invalid value of item: " + item.key();
                        break;
                    }
                } else {
                    result = "Invalid key: " + item.key();
                    break;
                }
            }
        } catch (exception &e){
            result = "Invalid payload!";
            cout << "Update object has invalid payload: " << e.what() << endl;
        }
        return result;
    }

    void TestbenchController::assess_blinking_states()
    {
        int green_correct_count = 0;
        int red_correct_count = 0;

        // Correct corner case samples (Low High Low) and (High Low High)
        if (BLINKING_SAMPLING_SIZE >= 6)
        {
            for (uint8_t k = 0; k < BLINKING_SAMPLING_SIZE; k++)
            {
                switch(k)
                {
                    case 0:
                    case BLINKING_SAMPLING_SIZE-1:
                        // corner case, mitigated further in this function
                    break;
                    default:
                        if ((greenLedSampling[k-1] && !greenLedSampling[k] && greenLedSampling[k+1])
                               || (!greenLedSampling[k-1] && greenLedSampling[k] && !greenLedSampling[k+1]))
                        {
                            greenLedSampling[k] = greenLedSampling[k-1];
                            green_correct_count++;
                        }
                        if ((redLedSampling[k-1] && !redLedSampling[k] && redLedSampling[k+1])
                           || (!redLedSampling[k-1] && redLedSampling[k] && !redLedSampling[k+1]))
                        {
                            redLedSampling[k] = redLedSampling[k-1];
                            red_correct_count++;
                        }
                    break;
                }
            }
        }

        const uint8_t nmb_transitions_threshold_2hz = 3;
        const uint8_t nmb_transitions_threshold_1hz = 1;

        uint8_t transitions_on_green = 0;
        uint8_t transitions_on_red = 0;

        uint8_t nmb_of_high_on_green = 0;
        uint8_t nmb_of_low_on_green = 0;

        uint8_t nmb_of_high_on_red = 0;
        uint8_t nmb_of_low_on_red = 0;

        for (uint8_t i = 1; i < BLINKING_SAMPLING_SIZE; i++)
        {
            if (greenLedSampling[i])
                nmb_of_high_on_green++;
            else
                nmb_of_low_on_green++;

            if (redLedSampling[i])
                nmb_of_high_on_red++;
            else
                nmb_of_low_on_red++;

            if (greenLedSampling[i] != greenLedSampling[i-1])
                transitions_on_green++;

            if (redLedSampling[i] != redLedSampling[i-1])
                transitions_on_red++;
        }

        // Green
        if (transitions_on_green == 0)
        {
            greenLedState = (greenLedSampling[0]) ? LedState::ON : LedState::OFF;
        }
        else if (transitions_on_green >= nmb_transitions_threshold_2hz)
        {
            greenLedState = LedState::f_2Hz;
        }
        else if (transitions_on_green >= nmb_transitions_threshold_1hz)
        {
            // Solution for corner case when first or last byte are erroneus and we should not blink.
            if (nmb_of_high_on_green == 1)
            {
                greenLedState = LedState::OFF;
            }
            else if (nmb_of_low_on_green == 1)
            {
                greenLedState = LedState::ON;
            }
            else
            {
                greenLedState = LedState::f_1Hz;
            }
        }
        // Red
        if (transitions_on_red == 0)
        {
            redLedState = (redLedSampling[0]) ? LedState::ON : LedState::OFF;
        }
        else if (transitions_on_red >= nmb_transitions_threshold_2hz)
        {
            redLedState = LedState::f_2Hz;
        }
        else if (transitions_on_red >= nmb_transitions_threshold_1hz)
        {
            // Solution for corner case when first or last byte are erroneus and we should not blink.
            if (nmb_of_high_on_red == 1)
            {
                redLedState = LedState::OFF;
            }
            else if (nmb_of_low_on_red == 1)
            {
                redLedState = LedState::ON;
            }
            else
            {
                redLedState = LedState::f_1Hz;
            }
        }
    }

    void TestbenchController::mayday_loop()
    {
        memset(greenLedSampling,false,BLINKING_SAMPLING_SIZE);
        memset(redLedSampling,false,BLINKING_SAMPLING_SIZE);
        uint8_t i = 0;
        sleep(1);
        while(true)
        {
            if (i == BLINKING_SAMPLING_SIZE)
            {
                i = 0;
                assess_blinking_states();
            }
            else
            {
                // Port 23 will be the green LED
                // The new red LED is connected to Port 10 of the same expander.
                IO io_green;
                IO io_red;

                int green_high_count = 0;
                int red_high_count = 0;

                for (int z = 0; z < 6; z++)
                {

                    if (green_high_count == 0)
                    {
                        get_io_live(io_green, IO_EXPANDER_0, 23);
                        if (io_green.status == IoState::HIGH)
                        {
                            green_high_count++;
                            break;
                        }
                    }
                    switch(z)
                    {
                        case 0:
                            usleep(300);
                        break;
                        case 1:
                            usleep(300);
                        break;
                        case 2:
                            usleep(1800);
                        break;
                        case 3:
                            usleep(300);
                        break;
                        case 4:
                            usleep(300);
                        break;
                        //case 5:
                            //nothing
                    }
                }

                // Sleep between loops
                //usleep(500);

                for (int z = 0; z < 6; z++)
                {
                    if (red_high_count == 0)
                    {
                        get_io_live(io_red, IO_EXPANDER_0, 10);
                        if (io_red.status == IoState::HIGH)
                        {
                            red_high_count++;
                            break;
                        }
                    }
                    switch(z)
                    {
                        case 0:
                            usleep(300);
                        break;
                        case 1:
                            usleep(300);
                        break;
                        case 2:
                            usleep(1800);
                        break;
                        case 3:
                            usleep(300);
                        break;
                        case 4:
                            usleep(300);
                        break;
                        //case 5:
                            //nothing
                    }
                }

                greenLedSampling[i] = (green_high_count > 0) ? true : false;
                redLedSampling[i] = (red_high_count > 0) ? true : false;
                i++;
            }
            usleep(50000); //50ms
        }
    }

    TestbenchController::TestbenchController() :
        ioexp_controller_instance(IoExpanderLogic::get_instance()),
        maydayLoop(&TestbenchController::mayday_loop, this)
    {
        ios[0].id = 29; // IO #29 in the IO Exp
        ios[0].status = IoState::LOW;

        ios[1].id = 4; // IO #4 in the IO Exp
        ios[1].status = IoState::LOW;

        ios[2].id = 5; // IO #5 in the IO Exp
        ios[2].status = IoState::LOW;

        ios[3].id = 18; // IO #18 in the IO Exp
        ios[3].status = IoState::LOW;

        ios[4].id = 19; // IO #19 in the IO Exp
        ios[4].status = IoState::LOW;

        ios[5].id = 24; // IO #24 in the IO Exp
        ios[5].status = IoState::LOW;

        ios[6].id = 25; // IO #25 in the IO Exp
        ios[6].status = IoState::LOW;

        is_sp25();

        port_names_file = FileDriver(port_names_persisted_file, to_json(restore_default_port()));

        init_slaves();
        initialize_port();
    }

    vector<vport::port_data_t> TestbenchController::load_ports() {
        vector<vport::port_data_t> result;
        json port_json = port_names_file.get();
        uint16_t counter = 0;
        for(auto &elem : port_json) {
            vport::port_data_t port;
            port.id = (get_json_value<int>(elem, ppname::S_ID, 0) << 8) & 0xFF00;
            port.id |= get_json_value<int>(elem, ppname::P_ID, 0) & 0xFF;
            port.name = get_json_value<string>(elem, ppname::NAME, "");
            port.device_name = get_json_value<string>(elem, ppname::D_NAME, "");
            port.power_supply = vport::power_sel_t(get_json_value<int>(elem, ppname::PS_ID, 0));
            port.umess = get_json_value<bool>(elem, ppname::UM_STATUS, false);
            port.priority = ++counter;
            result.push_back(port);
        }
        return result;
    }

    json TestbenchController::to_json(vector<vport::port_data_t> ports) {
        json ports_json = json::array();

        for(auto &port : ports) {
            json elem;
            elem[ppname::S_ID] = (port.id >> 8) & 0xFF;
            elem[ppname::P_ID] = port.id & 0xFF;
            elem[ppname::NAME] = port.name;
            elem[ppname::D_NAME] = port.device_name;
            elem[ppname::PS_ID] = (int)port.power_supply;
            elem[ppname::UM_STATUS] = port.umess;
            ports_json.push_back(elem);
        }
        return ports_json;
    }

    vector<vport::port_data_t> TestbenchController::restore_default_port() {
        vector<vport::port_data_t> port_list;
        vport::port_data_t port;
        uint16_t counter = 0;
        // Slave #2
        port.id = 0x0200; port.name = "Port A"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0202; port.name = "Port B"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0201; port.name = "Port C"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0204; port.name = "Port D"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0203; port.name = "Port E"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0205; port.name = "Front"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));

        // Slave #3
        port.id = 0x0300; port.name = "Port 1-1"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0301; port.name = "Port 1-2"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0302; port.name = "Port 2-1"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0303; port.name = "Port 2-2"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0304; port.name = "Port 2-3"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0305; port.name = "Port 3-1"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0306; port.name = "Port 3-2"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        port.id = 0x0307; port.name = "Port 3-3"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));

        // Slave #2 Items pushed to the end
        port.id = 0x0206; port.name = "PWR Banana out"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));

        if(ioexp_controller_instance.is_sec_io()) {
            port.id = 0x0901; port.name = "Display_1"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
            port.id = 0x0902; port.name = "Display_2"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
            port.id = 0x0903; port.name = "Display_3"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
            port.id = 0x0904; port.name = "Display_4"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
            port.id = 0x0905; port.name = "Display_5"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
            port.id = 0x0906; port.name = "Display_6"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        } else {
            port.id = 0x0207; port.name = "PWR Display"; port.priority = ++counter; port_list.push_back(vport::port_data_t(port));
        }
        return port_list;
    }

    void TestbenchController::init_slaves() {
        std::shared_ptr<vslave::VirtualSlave> slave2 = std::make_shared<vslave::VirtualSlave>(2, MCP2517FD::get_instance(), const_efuse_list, delay_list);
        std::shared_ptr<vslave::VirtualSlave> slave3 = std::make_shared<vslave::VirtualSlave>(3, MCP2517FD::get_instance(), const_efuse_list, delay_list);
        std::shared_ptr<vslave::VirtualSlave> slave9 = std::make_shared<vslave::VirtualSlave>(9, MCP2517FD::get_instance(), const_efuse_list, delay_list);
        MCP2517FD::get_instance().add_observer(std::shared_ptr<vslave::VirtualSlave>(slave2));
        MCP2517FD::get_instance().add_observer(std::shared_ptr<vslave::VirtualSlave>(slave3));
        slaves.push_back(slave2);
        slaves.push_back(slave3);
        slaves.push_back(slave9);
        this_thread::sleep_for(chrono::seconds(5));
    }

    void TestbenchController::set_clamps_mode_manual(bool status) {
        if(this->c30 && status){
            this->c30b = true;
            this->c30f = true;
        } else {
            this->c30b = false;
            this->c30f = false;
        }

        for(auto slave : slaves) {
            if(status) slave->set_clamp(this->c30, this->c30b, this->c30f);
            slave->set_manual(status);
        }
    }

    bool TestbenchController::add_port(uint16_t id, std::shared_ptr<vport::VirtualPortAbstract> port) {
        bool result = false;
        for(auto slave : slaves) {
            result |= slave->add_port(id, port);
            if(result){
                break;
            }
        }
        return result;
    }

    void TestbenchController::set_port_delay_and_cable(vport::port_data_t &port_data, uint16_t cable_id) {
        port_data.cable_id = cable_id;
    }

    std::shared_ptr<vport::VirtualPortAbstract> TestbenchController::factory_get_port(vport::port_data_t port_data) {
        std::shared_ptr<vport::VirtualPortAbstract> port;
        switch((int)port_data.id) {
            case 0x0901:
                set_port_delay_and_cable(port_data, 0xFFFAU);
                port = std::make_shared<vport::VirtualPortDisplayMainBcp>(port_data, 26, ioexp_controller_instance, 24, 31);
                break;
            case 0x0902:
                set_port_delay_and_cable(port_data, 0xFFFBU);
                port = std::make_shared<vport::VirtualPortDisplayBcp>(port_data, 29, ioexp_controller_instance);
                break;
            case 0x0903:
                set_port_delay_and_cable(port_data, 0xFFFCU);
                port = std::make_shared<vport::VirtualPortDisplayBcp>(port_data, 27, ioexp_controller_instance);
                break;
            case 0x0904:
                set_port_delay_and_cable(port_data, 0xFFFDU);
                port = std::make_shared<vport::VirtualPortDisplayBcp>(port_data, 28, ioexp_controller_instance);
                break;
            case 0x0905:
                set_port_delay_and_cable(port_data, 0xFFFEU);
                port = std::make_shared<vport::VirtualPortDisplayBcp>(port_data, 25, ioexp_controller_instance);
                break;
            case 0x0906:
                set_port_delay_and_cable(port_data, 0xFFFFU);
                port = std::make_shared<vport::VirtualPortDisplayBcp>(port_data, 30, ioexp_controller_instance);
                break;
            default:
                port = std::make_shared<vport::VirtualPortStandardBcp>(port_data);
                break;
        }
        return port;
    }

    void TestbenchController::initialize_port()
    {
        vector<vport::port_data_t> port_list = load_ports();
        for(auto &elem : port_list) {
            set_port_umess_available(elem);
            set_port_source_selectable(elem);
            add_port(elem.id, factory_get_port(elem));
        }
    }

    void TestbenchController::set_port_umess_available(vport::port_data_t &port_data) {
        switch((int)port_data.id) {
            case 0x0200 :
            case 0x0201 :
            case 0x0202 :
            case 0x0206 :
            case 0x0901 :
            case 0x0902 :
            case 0x0903 :
            case 0x0904 :
            case 0x0905 :
            case 0x0906 :
                port_data.umess_available = false;
                break;
            default:
                port_data.umess_available = true;
                break;
        }
    }

    void TestbenchController::set_port_source_selectable(vport::port_data_t &port_data) {
        switch((int)port_data.id) {
            case 0x0902 :
            case 0x0903 :
            case 0x0904 :
            case 0x0905 :
            case 0x0906 :
                port_data.source_sel = false;
                break;
            default:
                port_data.source_sel = true;
                break;
        }
    }

    void TestbenchController::get_mayday(MayDayStatus& _return)
    {
        _return.green = greenLedState;
        _return.red = redLedState;
    }


    void TestbenchController::get_speaker(Speaker& _return) {
        printf("get_speaker\n");
        //P21{true,  IO_MODE_OUTPUT,"Switch AMP-RAM"," Default LOW = Speaker from ram (GUI)"},
        IO io;
        get_io(io, IO_EXPANDER_0, SPEAKER);
        if (io.status == IoState::LOW) {
            _return.type = SpeakerType::RAM;
        } else if (io.status == IoState::HIGH) {
            _return.type = SpeakerType::BOOSTER;
        } else {
            cout << "[WARN] unmapped IO state!" << endl;
        }
    }

    void TestbenchController::set_speaker(const Speaker& spk) {
        printf("set_speaker\n");
        //P21 {true,  IO_MODE_OUTPUT,"Switch AMP-RAM"," Default LOW = Speaker from ram (GUI)"},
        if (spk.type == SpeakerType::BOOSTER) {
            set_io(IO_EXPANDER_0, SPEAKER, true);
        } else if (spk.type == SpeakerType::RAM) {
            set_io(IO_EXPANDER_0, SPEAKER, false);
        } else {
            cout << "[WARN] Unmapped speaker type!" << endl;
        }
    }

    void TestbenchController::get_can2bcp(CAN2BCP& _return) {
        printf("get_can2bcp\n");
        // P26 {true,  IO_MODE_OUTPUT,"BCP_CAN_SELECT","Default: LOW (not interrupted) if check box is selected: HIGH (interrupted)"},
        IO io;
        get_io(io, IO_EXPANDER_0, BCP_CAN_SELECT);
        if (io.status == IoState::LOW) {
            _return.type = CAN2BCPState::CLOSE;
        } else if (io.status == IoState::HIGH) {
            _return.type = CAN2BCPState::OPEN;
        } else {
            cout << "[WARN] unmapped IO state!" << endl;
        }
    }

    void TestbenchController::set_can2bcp(const CAN2BCP& c2b) {
#ifdef DEBUG_TB
        printf("set_can2bcp\n");
#endif // DEBUG_TB
        // P26 {true,  IO_MODE_OUTPUT,"BCP_CAN_SELECT","Default: LOW (not interrupted) if check box is selected: HIGH (interrupted)"},
        if (c2b.type == CAN2BCPState::CLOSE) {
            set_io(IO_EXPANDER_0, BCP_CAN_SELECT,false);
        } else if (c2b.type == CAN2BCPState::OPEN) {
            set_io(IO_EXPANDER_0, BCP_CAN_SELECT,true);
        } else {
            cout << "[WARN] Unmapped option for CAN2BCP function!" << endl;
        }
    }

    bool TestbenchController::is_speaker_muted() {
        // P17 {true,  IO_MODE_OUTPUT,"Switch Speaker-Headphone","Default HIGH = Speaker Off (GUI)"},
        IO io;
        get_io(io, IO_EXPANDER_0, MUTED_STATE);
        if (io.status == IoState::LOW) {
            return false;
        } else if (io.status == IoState::HIGH) {
            return true;
        } else {
            cout << "[WARN] unmapped IO state," << endl;
        }
        return false;
    }

    bool TestbenchController::set_mute_status() {
#ifdef DEBUG_TB
        printf("set_mute_status\n");
#endif // DEBUG_TB
        //P17 {true,  IO_MODE_OUTPUT,"Switch Speaker-Headphone","Default HIGH = Speaker Off (GUI)"}
        //Meaning: Speaker muted / headphone in use -> HIGH logical state (true)
        //         Speaker in use / not muted -> LOW logical state (false)
        set_io(IO_EXPANDER_0, MUTED_STATE,!is_speaker_muted());
        return is_speaker_muted();
    }

    void TestbenchController::get_all_ports(string& _return)
    {

        vector<vport::port_data_t> ports;
	    for(auto slave : slaves) {
            vector<vport::port_data_t> ports_from_slave = slave->get_ports();
    	    ports.insert(ports.end(), ports_from_slave.begin(), ports_from_slave.end());
	    }
        std::sort(ports.begin(), ports.end());
	    json port_array = json::array();
	    for(auto item : ports) {
            if(item.status) {
	            json port;
                port[pin::PS_ID] = (int)item.power_supply;
                port[pin::STATUS] = item.status ? "online" : "offline";
                port[pin::PS_STATUS] = item.power_on;
                port[pin::UMESS_STATUS] = item.umess;

                port[pin::ID] = item.id;
                port[pin::NAME] = item.name;
                port[pin::SOURCE_SELECTABLE] = item.source_sel;
                port[pin::DEVICE_NAME] = item.device_name;

                port[pin::EFUSE_VISIBLE] = item.efuse_visible;
                stringstream stream;
                stream << setfill ('0') << setw(sizeof(uint64_t)*2-1) << hex << item.efuse;
                port[pin::EFUSE] = stream.str();
                port[pin::EFUSE_EDITABLE] = item.efuse_editable;
                port[pin::CLAMP_SELECTION] = item.clamp_selection;

                port[pin::CLAMP_SELECTION_AVAILABLE] = item.clamp_sel_availabel;
                port[pin::UMESS_AVAILABLE] = item.umess_available;
                port[pin::DELAY_TIME] = item.delay_time;
                port_array.insert(port_array.end(), port);
            }
	    }
        _return = port_array.dump(4);
    }

    void TestbenchController::get_port(string& _return, const int16_t id)
    {
        bool result = false;
        vport::port_data_t port;
        json portJson;
        for(auto slave : slaves) {
            result |= slave->get_port(id, port);
            if(result){
                break;
            }
        }

        if(result) {
            portJson[pin::ID] = port.id;
            portJson[pin::PS_ID] = (int)port.power_supply;
            portJson[pin::DEVICE_NAME] = port.device_name;
            stringstream stream;
            stream << setfill ('0') << setw(sizeof(uint64_t)*2-1) << hex << port.efuse;
            portJson[pin::EFUSE] = stream.str();
            portJson[pin::UMESS_STATUS] = port.umess;
            portJson[pin::STATUS] = port.status ? "online" : "offline";
            portJson[pin::PS_STATUS] = port.power_on;
            portJson[pin::NAME] = port.name;
            portJson[pin::SOURCE_SELECTABLE] = port.source_sel;
            portJson[pin::EFUSE_VISIBLE] = port.efuse_visible;
            portJson[pin::EFUSE_EDITABLE] = port.efuse_editable;
            portJson[pin::CLAMP_SELECTION] = port.clamp_selection;
            portJson[pin::CLAMP_SELECTION_AVAILABLE] = port.clamp_sel_availabel;
            portJson[pin::UMESS_AVAILABLE] = port.umess_available;
            portJson[pin::DELAY_TIME] = port.delay_time;
            _return = portJson.dump(4);
        } else {
            _return = "";
        }
    }

    bool TestbenchController::update_port_device_name(uint16_t id, string name) {
	    bool result = false;
        for(auto slave : slaves) {
            result |= slave->set_device_name(id, name);
        }
	    return result;
    }

    bool TestbenchController::update_port_umess(uint16_t id, bool umess) {
        bool result = false;
        for(auto slave : slaves) {
            result |= slave->set_umess(id, umess);
        }
        return result;
    }

    bool TestbenchController::update_port_ps(uint16_t id, vport::power_sel_t ps) {
        bool result = false;
        for(auto slave : slaves) {
            result |= slave->set_power_supply(id, ps);
        }
        return result;
    }

    bool TestbenchController::update_clamp_sel(uint16_t id, bool is_30b) {
        for(auto slave : slaves) {
            slave->clamp_sel_set_30b(id, is_30b);
        }
        return true;
    }

    void TestbenchController::update_port(portUpdateResp& _return, const std::string& update, const int16_t id)
    {
        json update_obj;
        try {
            update_obj = json::parse(update);
        } catch (...){
            update_obj = json();
        }
        if(update_obj.empty()){
            cout << "[WARNING] Invalid request payload format or payload is empty." << endl;
            json resp;
            resp[response::error::ERROR] = "Invalid request.";
            resp[response::error::DETAILS] = "Invalid request payload format or payload is empty.";
            _return.statusCode = 400;
            _return.payload = resp.dump(4);
            return;
        }
        string invalid_str = check_update_content(update_obj);
        if(0 < invalid_str.size()) {
            cout << "[WARNING] Invalid update content." << endl;
            json resp;
            resp[response::error::ERROR] = "Invalid request payload.";
            resp[response::error::DETAILS] = invalid_str;
            _return.statusCode = 400;
            _return.payload = resp.dump(4);
            return;
        }

        for(auto &item : update_obj.items())
        {
            if (item.key() == pin::DEVICE_NAME)
            {
                update_port_device_name(id, string(item.value()));
            } else if (item.key() == pin::UMESS_STATUS) {
                update_port_umess(id, item.value());
            } else if (item.key() == pin::PS_ID) {
                update_port_ps(id, (vport::power_sel_t)item.value());
            } else if (item.key() == pin::CLAMP_SELECTION) {
                update_clamp_sel(id, item.value() == vport::clamp_selection::C_30B);
            }
        }
        vector<vport::port_data_t> ports;
        for(auto slave : slaves) {
            vector<vport::port_data_t> ports_from_slave = slave->get_ports();
            ports.insert(ports.end(), ports_from_slave.begin(), ports_from_slave.end());
        }
        std::sort(ports.begin(), ports.end());
        port_names_file.save(to_json(ports));
        _return.statusCode = 200;
        _return.payload = get_updated_port(id);
    }

    void TestbenchController::get_io_live(IO& _return, const int8_t exp, const int8_t id)
    {
        if (ioexp_controller_instance.get_logical_io_state(id, exp)) {
            _return.status = IoState::HIGH;
        } else {
            _return.status = IoState::LOW;
        }
    }

    void TestbenchController::get_io(IO& _return, const int8_t exp, const int8_t id)
    {
        if (ioexp_controller_instance.get_logical_io_state(id, exp)) {
            _return.status = IoState::HIGH;
        } else {
            _return.status = IoState::LOW;
        }
    }

    void TestbenchController::dump_all_ios(std::string& _return) {
#ifdef DEBUG_TB
        printf("dump_all_ios\n");
#endif // DEBUG_TB
         _return = ioexp_controller_instance.get_all_io_states();
    }

    bool TestbenchController::set_io(const int8_t exp, const int8_t id, const bool state)
    {
#ifdef DEBUG_TB
        cout << "set_io(" << (int)id << "," << state << ")" << endl;
#endif // DEBUG_TB
        return ioexp_controller_instance.set_logical_io_state(exp, id, state);
    }

    bool TestbenchController::send_io_pulse(const int8_t exp, const int8_t id, const int64_t msecs)
    {
#ifdef DEBUG_TB
        printf("send_io_pulse\n");
#endif // DEBUG_TB
        return ioexp_controller_instance.send_pulse(exp,id,msecs);
    }

    void TestbenchController::get_microphone(Microphone& _return) {
        printf("get_microphone\n");
        //Pin #9 Switch Mic to RAM | LOW: (WAVE) / HIGH: (NO WAVE)
        IO io;
        get_io(io, IO_EXPANDER_0, MICROPHONE);
        if (io.status == IoState::LOW) {
            _return.type = MicrophoneType::WAVE;
        } else if (io.status == IoState::HIGH) {
            _return.type = MicrophoneType::NO_WAVE;
        }
    }

    bool TestbenchController::set_microphone(const Microphone& mc) {
        printf("set_microphone\n");
        //Pin #9 Switch Mic to RAM | LOW: (WAVE) / HIGH: (NO WAVE)
        if (mc.type == MicrophoneType::WAVE) {
            return set_io(IO_EXPANDER_0, MICROPHONE,false);
        } else if (mc.type == MicrophoneType::NO_WAVE) {
            return set_io(IO_EXPANDER_0, MICROPHONE,true);
        }
        cout << "[WARN] Unmapped Microphone parameter. No action taken!" << endl;
        return false;
    }

    bool TestbenchController::press_startstop_from_pwf_flow() {
        printf("press_startstop_from_pwf_flow\n");
        // P7 {true,  IO_MODE_OUTPUT,"SST","Default: LOW If SST (Start-Stop) Button is pressed: Pulse for 100 miliseconds"},
        return send_io_pulse(IO_EXPANDER_0, 7, 100);
    }

    bool TestbenchController::press_startstop_from_ui() {
        printf("press_startstop_from_ui\n");
        Peripherals::get_instance().press_startstop();
        return true;
    }

    // is SP25 available
    bool TestbenchController::is_sp25() {
        static bool isSpChecked = false;
        static bool isSp25 = false;

        if(!isSpChecked)
        {
            isSp25 = ioexp_controller_instance.is_sp25();
            isSpChecked = true;

            create_dir(sp21_path);
            port_names_persisted_file = sp21_path + port_names_persisted_file;
        }
        return isSp25;
    }

    void TestbenchController::create_dir(string dir)
    {
        const static mode_t mode = 0755;
        struct stat dirStat;
        if ((stat(dir.c_str(), &dirStat) == -1) || !S_ISDIR(dirStat.st_mode)){
            if( 0 != mkdir(dir.c_str(), mode)) {
                cout << "Cannot create directory " << dir << ". Reasen: "<< errno << " -> " << strerror(errno) << endl;
            }else{
                cout << "Directory " << dir << " has been created." << endl;
            }
        }
    }

    void TestbenchController::set_global_clamps(const bool kl30, const bool kl30b, const bool kl30f)
    {
        this->c30 = kl30;
        this->c30b = kl30b;
        this->c30f = kl30f;

        for(auto item : slaves) {
            item->set_clamp(this->c30, this->c30b, this->c30f);
        }
    }

    void TestbenchController::set_global_clamp_30(const bool status)
    {
        this->c30 = status;

        for(auto item : slaves) {
            item->set_clamp(this->c30, this->c30b, this->c30f);
        }
    }

    void TestbenchController::set_global_clamp_30b(const bool status)
    {
        this->c30b = status;

        for(auto item : slaves) {
            item->set_clamp(this->c30, this->c30b, this->c30f);
        }
    }

    void TestbenchController::set_global_clamp_30f(const bool status)
    {
        this->c30f = status;

        for(auto item : slaves) {
            item->set_clamp(this->c30, this->c30b, this->c30f);
        }
    }

    bool TestbenchController::get_global_clamp_30() {
        return c30;
    }

    bool TestbenchController::get_global_clamp_30b() {
        return c30b;
    }

    bool TestbenchController::get_global_clamp_30f() {
        return c30f;
    }

    bool TestbenchController::is_ruko() {
        bool result = false;
        for(auto item : slaves) {
            result |= item->is_ruko();
        }
        return result;
    }
}

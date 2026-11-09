#include <iostream>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <cstring>
#include <thread>
#include <linux/i2c-dev.h>
#include <sstream>
#include <fstream>
#include <sys/stat.h>

#include "ioexpanderlogic.h"

using json = nlohmann::json;

#define JSON_ID "id"
#define JSON_STATE "status"
#define JSON_IO "io"
#define JSON_NAME "name"

#define FLAPS_KEY 0
#define FLAPS_EXP 1
#define FLAPS_IO  2

#define IO_EXP  0
#define IO_ID   1
#define IO_NAME 2

static const pair<int8_t, uint8_t> persist_settings[] =
    {
        {0, 4},     // GPIO 1
        {0, 5},     // GPIO 2
        {0, 9},     // Mic/RAM
        {0, 18},    // GPIO 3
        {0, 19},    // GPIO 4
        {0, 21},    // AMP/RAM
        {0, 24},    // GPIO 5
        {0, 25},    // GPIO 6
        {0, 26},    // BCP/CAN select
        {0, 28}     // Eth OBD
    };

static const tuple<size_t, uint8_t, string> io_get_all_list[] =
    {
        {0, 29, "Bonnet"},
        {0, 4, "Digital Output 1"},
        {0, 5, "Digital Output 2"},
        {0, 18, "Relay 1"},
        {0, 19, "Relay 2"},
        {0, 24, "Relay 3"},
        {0, 25, "Relay 4"},
    };

static const tuple<string, uint8_t , uint8_t> flaps_metadata[] =
    {
        {"Bonnet",      0, 29},
        {"Door_DR",     1, 12},
        {"Door_PA",     1, 9},
        {"Door_DR_rear",1, 14},
        {"Door_PA_rear",1, 13},
        {"Rear_Screen", 1, 8},
        {"Tailgate",    1, 10},
    };

namespace ioexpanderlogic {

bool logical_io_16_state;
static string ioexp_states_file_name = "ioexp_states.json";
const static string sp21_path = "/IuK/sp21/";
const static string sp25_path = "/IuK/sp25/";

IoExpanderLogic::IoExpanderLogic() {
    tuple<bool,uint8_t,string,bool> sp1_pinmodes[] =
    {
        /*P0*/ {false, IO_MODE_DEFAULT,        "DO NOT USE",               IO_DEFAULT}, // DO NOT USE
        /*P1*/ {false, IO_MODE_DEFAULT,        "DO NOT USE",               IO_DEFAULT}, // DO NOT USE
        /*P2*/ {false, IO_MODE_DEFAULT,        "DO NOT USE",               IO_DEFAULT}, // DO NOT USE
        /*P3*/ {false, IO_MODE_DEFAULT,        "DO NOT USE",               IO_DEFAULT}, // DO NOT USE
        /*P4*/ {true,  IO_MODE_OUTPUT,         "GPIO_1",                   IO_LOW}, // GUI IO1 Default: LOW
        /*P5*/ {true,  IO_MODE_OUTPUT,         "GPIO_2",                   IO_LOW}, // GUI IO2 Default: LOW
        /*P6*/ {true,  IO_MODE_OUTPUT,         "LIN_SLP_N",                IO_HIGH}, // WakeUp for LIN transmitter (see datasheet) part of the driver
        /*P7*/ {true,  IO_MODE_OUTPUT,         "SST",                      IO_LOW}, // Default: LOW If SST (Start-Stop) Button is pressed: Pulse for 100 milliseconds
        /*P8*/ {true,  IO_MODE_OUTPUT,         "ECALL",                    IO_LOW}, // Default: LOW If ECALL is pressed (GUI) send HIGH pulse for 1s"}
        /*P9*/ {true,  IO_MODE_OUTPUT,         "Switch Mic to RAM",        IO_HIGH}, // Default: HIGH (NoWAVE) - LOW: (Wave)
        /*P10*/{true,  IO_MODE_INPUT_WO_PULLUP,"MAYDAY_LED_SENSE_RED",     IO_LOW}, // Default: LOW Red LED not blinking
        /*P11*/{true,  IO_MODE_OUTPUT,         "!PSU 5V EN",               IO_HIGH}, // Default High = output enabled (use PullUp) not used at this moment PullUp on board"
        /*P12*/{true,  IO_MODE_OUTPUT,         "!INTERNAL_ECALL_OFF",      IO_HIGH}, // Default: HIGH
        /*P13*/{true,  IO_MODE_OUTPUT,         "!PSU_Var EN",              IO_HIGH}, // Default HIGH (output enabled"
        /*P14*/{true,  IO_MODE_OUTPUT,         "!PSU 3v3 EN",              IO_HIGH}, // Default HIGH = output enabled (use PullUp) not used at this moment PullUp on board
        /*P15*/{true,  IO_MODE_OUTPUT,         "!Reset Slave uC",          IO_HIGH}, //Default HIGH LOW resets all connected slaves PullUp on board
        /*P16*/{true,  IO_MODE_OUTPUT,         "!EN_Slave_uC",             IO_HIGH}, // Default LOW HIGH activates first slave controller (startup Daisy Chain) PullUp on board
        /*P17*/{true,  IO_MODE_OUTPUT,         "Switch Speaker-Headphone", IO_HIGH}, // Default HIGH = Speaker Off (GUI)
        /*P18*/{true,  IO_MODE_OUTPUT,         "GPIO_3",                   IO_LOW}, // GUI IO3 Default: LOW
        /*P19*/{true,  IO_MODE_OUTPUT,         "GPIO_4",                   IO_LOW}, // GUI IO4 Default: LOW
        /*P20*/{true,  IO_MODE_OUTPUT,         "Ethernet Multiplexer",     IO_LOW}, // "Ethernet Multiplexer" Default: LOW
        /*P21*/{true,  IO_MODE_OUTPUT,         "Switch AMP-RAM",           IO_LOW}, // Default LOW = Speaker from ram (GUI)
        /*P22*/{true,  IO_MODE_OUTPUT,         "USB Hub Reset",            IO_HIGH}, // Default: HIGH If reset of USB Controller necessary pull LOW (PullUp on board)
        /*P23*/{true,  IO_MODE_INPUT_WO_PULLUP,"MAYDAY_LED_SENSE_GREEN",   IO_LOW}, // Default: LOW - Check Status of Mayday LED. If HIGH, UI should be blinking.
        /*P24*/{true,  IO_MODE_OUTPUT,         "GPIO_5",                   IO_LOW}, // GUI IO5 Default: LOW
        /*P25*/{true,  IO_MODE_OUTPUT,         "GPIO_6",                   IO_LOW}, // GUI IO6 Default: LOW
        /*P26*/{true,  IO_MODE_OUTPUT,         "BCP_CAN_SELECT",           IO_LOW}, // Default: LOW (not interrupted) if check box is selected: HIGH (interrupted)
        /*P27*/{true,  IO_MODE_OUTPUT,         "ETH_WUP",                  IO_LOW}, // Default: LOW If WUP is pressed (GUI) send HIGH pulse for 500ms
        /*P28*/{true,  IO_MODE_OUTPUT,         "ETH_OBD_SW",               IO_HIGH}, // Default HIGH If OBD Eth.Act. Is pressed change state accordingly
        /*P29*/{true,  IO_MODE_OUTPUT,         "Haubenkontakt(GPIO0)",     IO_LOW}, // IO 0 (GUI )Default: HIGH (Hood open) if activated switch to LOW (Hood closed)
        /*P30*/{true,  IO_MODE_INPUT_WO_PULLUP,"KL30F Vsense",             IO_LOW}, // If HIGH and Mode = automatic (GUI) Switch Clamp 30F to HIGH
        /*P31*/{true,  IO_MODE_OUTPUT,         "MAX7300_INT",              IO_LOW} // Configurable output for interrupts
    };

    driver_vector.push_back(make_shared<max7300::MAX7300>("/dev/i2c-11", 0x40, sp1_pinmodes));

    tuple<bool,uint8_t,string,bool> sp2_pinmodes[] =
    {
        /*P0*/ {false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P1*/ {false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P2*/ {false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P3*/ {false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P4*/ {true,  IO_MODE_OUTPUT,      "Touch Enable",         IO_HIGH},    // High Impedance
        /*P5*/ {false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P6*/ {false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P7*/ {false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P8*/ {true,  IO_MODE_OUTPUT,      "Heckklappenfenster",   IO_HIGH},    // Window closed
        /*P9*/ {true,  IO_MODE_OUTPUT,      "Klappe_Tuer_BF",       IO_LOW},    // Door_PA closed
        /*P10*/{true,  IO_MODE_OUTPUT,      "Heckklappe",           IO_HIGH},    // Window closed
        /*P11*/{false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P12*/{true,  IO_MODE_OUTPUT,      "Klappe_Tuer_FA",       IO_LOW},    // Door closed - Door_DR
        /*P13*/{true,  IO_MODE_OUTPUT,      "Klappe_Tuer_BF_Hinten",IO_LOW},    // Door closed - Door_PA_rear
        /*P14*/{true,  IO_MODE_OUTPUT,      "Klappe_Tuer_FA_Hinten",IO_LOW},    // Door closed - Door_DR_rear
        /*P15*/{false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P16*/{true,  IO_MODE_INPUT_WO_PULLUP,"SP Sense",          IO_LOW},     // LOW == SP21 ; HIGH == SP25
        /*P17*/{true,  IO_MODE_OUTPUT,      "Switch R120 CAN1",     IO_LOW},     // If SP21 then LOW; If SP25 then HIGH
        /*P18*/{false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P19*/{false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P20*/{false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P21*/{false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P22*/{false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P23*/{false, IO_MODE_DEFAULT,     "DO NOT USE",           IO_DEFAULT}, // DO NOT USE
        /*P24*/{true,  IO_MODE_OUTPUT,      "REAIS_7",              IO_LOW},
        /*P25*/{true,  IO_MODE_OUTPUT,      "REAIS_5",              IO_LOW},
        /*P26*/{true,  IO_MODE_OUTPUT,      "REAIS_1",              IO_LOW},
        /*P27*/{true,  IO_MODE_OUTPUT,      "REAIS_3",              IO_LOW},
        /*P28*/{true,  IO_MODE_OUTPUT,      "REAIS_4",              IO_LOW},
        /*P29*/{true,  IO_MODE_OUTPUT,      "REAIS_2",              IO_LOW},
        /*P30*/{true,  IO_MODE_OUTPUT,      "REAIS_6",              IO_LOW},
        /*P31*/{true,  IO_MODE_OUTPUT,      "REAIS_8",              IO_LOW}
    };
    driver_vector.push_back(make_shared<max7300::MAX7300>("/dev/i2c-11", 0x45, sp2_pinmodes));

    logical_io_16_state = get_logical_io_state(16,1);

    if(logical_io_16_state){
        create_dir(sp25_path);
        ioexp_states_file_name = sp25_path + ioexp_states_file_name;
        set_logical_io_state(1, 17, true);
    } else {
        create_dir(sp21_path);
        ioexp_states_file_name = sp21_path + ioexp_states_file_name;
    }

    settings = FileDriver(ioexp_states_file_name, json::array());
    load_settings();
}

IoExpanderLogic& IoExpanderLogic::get_instance()
{
    static IoExpanderLogic instance;
    return instance;
}

bool IoExpanderLogic::check_permissions(int8_t io, int8_t id) {
    for(auto &item : persist_settings) {
        if((item.first == io) && (item.second == id)){
            return true;
        }
    }
    return false;
}

// bool IoExpanderLogic::get_logical_io_state_live(int8_t io_number, int8_t ioexp_id)
// {
//     if (ioexp_id+1 > (int8_t)driver_vector.size()) {
//         cout << "get_logical_io_state_live - invalid IO expander index: " << (int)ioexp_id << endl;
//         return false;
//     }

//     return driver_vector[ioexp_id]->get_logical_io_state_live(io_number) == max7300::GET_RESULT::HIGH;
// }

bool IoExpanderLogic::get_logical_io_state(int8_t io_number, int8_t ioexp_id)
{
    if (ioexp_id+1 > (int8_t)driver_vector.size()) {
        cout << "get_logical_io_state - invalid IO expander index: " << (int)ioexp_id << endl;
        return false;
    }

    return driver_vector[ioexp_id]->get_logical_io_state(io_number) == max7300::GET_RESULT::HIGH;
}

bool IoExpanderLogic::set_logical_io_state(int8_t ioexp_id, int8_t io_number, bool state)
{
    if (ioexp_id+1 > (int8_t)driver_vector.size()) {
        cout << __func__ << " - invalid IO expander index: " << (int)ioexp_id << endl;
        return false;
    }

    if (is_io28_locked && (io_number == 28)) {
        cout << __func__ << " - invalid IO index: " << (int)io_number << " of expander: " << (int)ioexp_id << endl;
        return false;
    }

    return driver_vector[ioexp_id]->set_logical_io_state(io_number, state);
}

bool IoExpanderLogic::send_pulse(int8_t io, int8_t id, int64_t long_msecs){
    if ((int8_t)driver_vector.size() <= io) return false;
    return driver_vector[io]->send_pulse(id, long_msecs);
}

string IoExpanderLogic::get_all_io_states() {
    json result = json::array();
    for(auto &item : io_get_all_list) {
        json elem;
        elem[JSON_ID] = get<IO_ID>(item);
        elem[JSON_NAME] = get<IO_NAME>(item);
        switch(driver_vector[get<IO_EXP>(item)]->get_logical_io_state(get<IO_ID>(item))) {
            case 0:
                elem[JSON_STATE] = "low";
                break;
            case 1:
                elem[JSON_STATE] = "high";
                break;
            default:
                elem[JSON_STATE] = "not available";
        }
        result.insert(result.end(), elem);
    }
    return result.dump(4);
}

void IoExpanderLogic::load_settings() {
    for(auto &elem : settings.get()) {
        if(elem.value(JSON_IO, 0) < (int8_t)driver_vector.size()){
            driver_vector[elem.value(JSON_IO, 0)]->set_logical_io_state(elem.value(JSON_ID, 0), elem.value(JSON_STATE, false));
        }
        cout << "Retrieved json element: " << elem.dump(4) << endl;
    }
}

void IoExpanderLogic::save_settings() {
    json file_content = json::array();
    json elem;
    for (auto &item : persist_settings) {
        elem[JSON_IO] = item.first;
        elem[JSON_ID] = item.second;
        elem[JSON_STATE] = get_logical_io_state(item.second, item.first);
        file_content.insert(file_content.end(), elem);
    }
    settings.save(file_content);
}
void IoExpanderLogic::reset_settings() {
    settings.save(json::array());
}

void IoExpanderLogic::reset_all_slaves()
{
    cout << "[io_expander_logic] Resetting all slaves (alternating state of I/O 15/16 for 1 sec)..." << endl;

    set_logical_io_state(0, 15, false);
    set_logical_io_state(0, 16, false);

    this_thread::sleep_for(chrono::milliseconds(1000));

    set_logical_io_state(0, 15, true);

    // this_thread::sleep_for(chrono::milliseconds(1000));

    set_logical_io_state(0, 16, true);
}

bool IoExpanderLogic::validate_flaps_settings(json & data, string payload) {
    try {
        data = json::parse(payload);
        int8_t idx;
        for(auto &elem : data.items()) {
            if( ((idx = get_flaps_idx(elem.key())) < 0) || (elem.value().type() != json::value_t::boolean)) {
                return false;
            }
        }
    } catch (...) {
        cout << "Flaps json payload is invalid." << endl;
        return false;
    }
    return true;
}

int8_t IoExpanderLogic::get_flaps_idx(const string key){
    // last index
    int8_t index = sizeof(flaps_metadata)/sizeof(*flaps_metadata) - 1;
    for(;index > -1 ; --index) {
        if(key == get<FLAPS_KEY>(flaps_metadata[index])) {
            break;
        }
    }
    return index;
}

string IoExpanderLogic::get_flaps() {
    json result;
    for(auto &item : flaps_metadata) {
        switch(driver_vector[get<FLAPS_EXP>(item)]->get_logical_io_state(get<FLAPS_IO>(item))) {
            case 0:
                result[get<FLAPS_KEY>(item)] = "low";
                break;
            case 1:
                result[get<FLAPS_KEY>(item)] = "high";
                break;
            default:
                result[get<FLAPS_KEY>(item)] = "not available";
        }
    }
    // As per specs, SP25 doesn't have Rear screen.
    if (is_sp25()) {
        result["Rear_Screen"] = "not available";
    }
    return result.dump(4);
}

string IoExpanderLogic::set_flaps(string payload) {
    json result;
    json data;
    if(validate_flaps_settings(data, payload)) {
        int8_t idx;
        for(auto &elem : data.items())
        {
            idx = get_flaps_idx(elem.key());
            set_logical_io_state(get<FLAPS_EXP>(flaps_metadata[idx]), get<FLAPS_IO>(flaps_metadata[idx]), elem.value());
        }
        result["status"] = true;
    } else {
        result["status"] = false;
    }
    return result.dump(4);
}

void IoExpanderLogic::turnoff_power() {
    set_logical_io_state(0, 14, false);
    set_logical_io_state(0, 11, false);

    this_thread::sleep_for(chrono::milliseconds(1000));

    set_logical_io_state(0, 14, true);
    set_logical_io_state(0, 11, true);
}

bool IoExpanderLogic::is_sp25(){
    // if second expander is connected and io value is high then true, otherwise false
    return logical_io_16_state;
}

bool IoExpanderLogic::is_sec_io() {
    // if status is different then "not available then true, otherwise false
    // condition is checked from "Service Pack" IO
    return driver_vector[1]->get_logical_io_state(16) != max7300::GET_RESULT::ERROR;
}

void IoExpanderLogic::create_dir(string dir) {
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

void IoExpanderLogic::lock_io28(bool lock) {
    is_io28_locked = lock;
}

} // namespace


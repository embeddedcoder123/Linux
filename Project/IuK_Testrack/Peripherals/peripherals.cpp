#include <string>
#include <future>
#include <iostream>
#include <fstream>
#include <unistd.h>
#include <chrono>
#include <bitset>

#include "exec.h"
#include "../include/json/json.hpp"
#include "peripherals.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>

using namespace std;
using namespace common;
using json = nlohmann::json;

#define CYCLIC_MSG_REASSESSMENT_INTERVAL_MS  2000

#define MAX_MSG_ID_EXTENDED   0x1FFFFFFF
#define MAX_MSG_ID_STANDARD   0x7FF

//#define DEBUG_CAN_EXT

namespace peripherals_core
{

template<typename T>
T get_json_value(json object, string key, T def) {
    try {
        def = object.value<T>(key, def);
    }catch(exception &e){
        cout << "Exception: " << e.what() << endl;
    }
    return def;
}

const string Peripherals::JSON_PWF_CODE = "pwf_status";
const string Peripherals::JSON_PWF_ALIVE = "pwf_active";
const string Peripherals::JSON_PWF_NAME = "pwf_name";

string can_schedules_file_name = "can_schedules.json";
string can_names_file_name = "can_names.json";
const string sp21_path = "/IuK/sp21/";
const string sp25_path = "/IuK/sp25/";

Peripherals::Peripherals() :
    ioexp_controller_instance(IoExpanderLogic::get_instance()),
    testbench_controller_instance(TestbenchController::get_instance()),
    can_controller_instance(MCP2517FD::get_instance()),
    ext_can_controller_instance(MCP2517FD_EXT::get_instance())
{
    clamp_mode = ClampMode::BCP;
    isSp25 = ioexp_controller_instance.is_sp25();
    if(isSp25) {
        create_dir(sp25_path);
        can_schedules_file_name = sp25_path + can_schedules_file_name;
        can_names_file_name = sp25_path + can_names_file_name;
    }else{
        create_dir(sp21_path);
        can_schedules_file_name = sp21_path + can_schedules_file_name;
        can_names_file_name = sp21_path + can_names_file_name;
    }

    can_names_file = FileDriver(can_names_file_name, json::array({"IuK-CAN", "Body CAN", "D-CAN", "AE-CAN"}));
    can_schedules_file = FileDriver(can_schedules_file_name, json::array());

    restore_settings();
    // ext_can_controller_instance.set_sleep(true);
    set_clamp_mode(ClampMode::BCP);
}

Peripherals& Peripherals::get_instance()
{
    static Peripherals instance;
    return instance;
}

ClampMode::type Peripherals::get_clamp_mode()
{
    return clamp_mode;
}

void Peripherals::set_clamp_mode(const ClampMode::type cm)
{
    clamp_mode = cm;
    // Clamp State Control logic (as per specs).
    if (cm == ClampMode::BCP) {
        testbench_controller_instance.set_clamps_mode_manual(false);
        ioexp_controller_instance.set_logical_io_state(0, 6,true); // LIN_SLP_N  (pin #6)
    } else {
        testbench_controller_instance.set_clamps_mode_manual(true);
        ioexp_controller_instance.set_logical_io_state(0, 6,false); // LIN_SLP_N  (pin #6)
    }
}

void Peripherals::restore_settings()
{
    can_names_file.save(json::array({"IuK-CAN", "Body CAN", "D-CAN", "AE-CAN"}));
    
    for(auto &element : can_names_file.get()) {
        try {
            can_names.push_back(element.get<string>());
        } catch(...) {
            continue;
        }
    }
    int idx = can_names.size();
        
    for (;idx < 4; ++idx) {
        can_names.push_back(string("CAN "+idx));
    }

    schedules.clear();

    for(auto &element : can_schedules_file.get()) {
        CAN_Device::type dev = static_cast<CAN_Device::type>(get_json_value(element, "can_device", 0));

        CAN_Message msg;
        msg.index_no = get_json_value(element, "index_no", 0);
        msg.msg_id = get_json_value(element, "msg_id", 0);
        msg.name = get_json_value(element, "name", string(""));
        msg.data = get_json_value(element, "data", string(""));
        msg.cyclic = get_json_value(element, "cyclic", false);
        msg.cycletime_ms = get_json_value(element, "cycletime_ms", 0);
        msg.is_running = false;

        schedules.push_back(make_pair(dev,msg));
    }

}

void Peripherals::save_names()
{
    lock_guard<mutex> lock(names_mutex);
    can_names_file.save(can_names);
}

void Peripherals::save_schedules()
{
    lock_guard<mutex> lock(schedules_mutex);
    json elems = json::array();
    for (auto &item : schedules) {
        json elem;

        elem["can_device"] = item.first;
        elem["index_no"] = item.second.index_no;
        elem["msg_id"] = item.second.msg_id;
        elem["name"] = item.second.name;
        elem["data"] = item.second.data;
        elem["cyclic"] = item.second.cyclic;
        elem["cycletime_ms"] = item.second.cycletime_ms;

        elems.push_back(elem);
    }
    can_schedules_file.save(elems);
}

void Peripherals::save_settings()
{
    save_names();
    save_schedules();
    ioexp_controller_instance.save_settings();
}

void Peripherals::reset_settings()
{
    cout << "Peripherals RESET received. Clearing all CAN-related settings and removing persisted values." << endl;
    can_names = {"IuK-CAN", "Body CAN", "D-CAN", "AE-CAN"};
    schedules.clear();
    save_names();
    save_schedules();
    ioexp_controller_instance.reset_settings();
}

//SST
void Peripherals::press_startstop()
{
    ext_can_controller_instance.start_stop_launcher();
}

//PWF Dropdown
bool Peripherals::set_pwf(int8_t code)
{
    return ext_can_controller_instance.set_pwf_flow_launcher(code);
}

string Peripherals::get_pwf() {
    return ext_can_controller_instance.get_pwf_led();
}

string Peripherals::get_pwf_code(){
    json pwf_resp;
    pwf_resp[JSON_PWF_CODE] = ext_can_controller_instance.get_pwf();
    pwf_resp[JSON_PWF_NAME] = ext_can_controller_instance.get_pwf_name();
    pwf_resp[JSON_PWF_ALIVE] = true;
    return pwf_resp.dump(4);
}

// CAN
void Peripherals::set_can_name(const CAN_Device::type dev, const std::string& name) {
    can_names[dev] = name;
    save_names();
}

string Peripherals::get_can_name(const CAN_Device::type dev) {
    try {
        return can_names[dev];
    } catch(...) {
        cout << "Couldn't retrieve name for CAN #" << (int)dev << endl;
        return "";
    }
}

void Peripherals::get_can_messages(vector<CAN_Message> & message_list, CAN_Device::type dev)
{
    message_list.clear();
    for (auto & value : schedules) {
        if (value.first == dev) {
            message_list.push_back(value.second);
        }
    }
}

CAN_Message Peripherals::get_can_message(CAN_Device::type dev, const int32_t number)
{
    for (auto & value : schedules) {
        if (value.first == dev && value.second.index_no == number) {
            return value.second;
        }
    }
    cout << "Couldn't find message for CAN ID:" << (int)dev << " and message index no:" << number << endl;
    return CAN_Message();
}

bool Peripherals::message_id_exists(CAN_Device::type dev, int32_t idx)
{
    for (auto & value : schedules)
    {
        if (value.first == dev && value.second.index_no == idx)
        {
            return true;
        }
    }
    return false;
}

int32_t Peripherals::generate_unused_msg_index(CAN_Device::type dev)
{
    int32_t new_idx = 0;
    srand(time(0));
    do
    {
        new_idx = 1 + (rand() % 1000);
    }
    while (message_id_exists(dev,new_idx));
    cout << "Assigned new message ID number: " << new_idx << endl;
    return new_idx;
}

bool Peripherals::validate_message(CAN_Device::type dev, CAN_Message & msg, string & remarks)
{
    if (msg.msg_id > MAX_MSG_ID_EXTENDED) {
        remarks = "Message ID provided was larger than the standard and couldn't be saved! (max.: 29 bits)";
        cout << remarks << endl;
        return false;
    }

    if (ext_can_controller_instance.is_can_dev_fd((uint8_t)dev))
    {
        if (msg.data.size() > 128) {
            remarks = "FD with sID detected - Payload length exceeds CAN 2.0 specification (max. 64 bytes). Changes were not saved!";
            cout << remarks << endl;
            return false;
        }
    }
    else
    {
        if (msg.data.size() > 16) {
            remarks = "Non-FD with sID detected - Payload length exceeds CAN 2.0 specification (max. 8 bytes). Changes were not saved!";
            cout << remarks << endl;
            return false;
        }
    }
    return true;
}

bool Peripherals::set_can_message(CAN_Device::type dev, CAN_Message msg, string & remarks)
{
    if (!validate_message(dev,msg,remarks))
    {
        return false;
    }

    // Adding a new message
    if (msg.index_no == 0)
    {
        msg.index_no = generate_unused_msg_index(dev);
        cout << dec << "Adding new CAN message #" << msg.index_no << endl;
        msg.is_running = false; // To ensure and avoid the editing of a running message.
        schedules.push_back(make_pair(dev,msg));
    }
    // Editing an existing message
    else
    {
        if (message_id_exists(dev,msg.index_no))
        {
            for (auto & value : schedules)
            {
                if (value.first == dev && value.second.index_no == msg.index_no)
                {
                    msg.is_running = false; // To ensure and avoid the editing of a running message.
                    cout << dec << "Updating CAN message #" << msg.index_no << endl;
                    value.second = msg;
                }
            }
        }
        else
        {
            cout << "Unable to edit CAN message #" << msg.index_no << "! (Not found)" << endl;
            return false;
        }
    }
    save_schedules();
    return true;
}

bool Peripherals::start_cyclic_sending(CAN_Device::type dev, const int32_t index_no)
{
    for (auto & v : schedules)
    {
        if (v.first == dev && v.second.index_no == index_no)
        {
            if (v.second.cyclic)
            {
                if (!v.second.is_running)
                {
                    lock_guard<mutex> lock(msg_thread_launcher_mutex);

                    auto new_entry = make_pair(dev, index_no);
                    if(msg_sender_tasks.find(new_entry) == msg_sender_tasks.end())
                    {
                        msg_sender_tasks.insert(new_entry);
                        v.second.is_running = true;
                        thread t(&Peripherals::message_sender, this, v.second, v.first);
                        t.detach();
                        return true;
                    }
                    else
                    {
                        cout << "CAN message #" << index_no << " had its thread still running. Can't launch a new one!" << endl;
                        return false;
                    }
                }
                else
                {
                    cout << "CAN message #" << index_no << " had its state already set to running!" << endl;
                    return false;
                }
            }
            else
            {
                cout << "Message #" << index_no << " is not a cyclic message. Sending a single message..." << endl;
                // Sends a one-off message to external can device
                ext_can_controller_instance.send_can_frame(v.second.msg_id, v.second.data, (uint8_t)dev);
                return true;
            }
        }
    }
    cout << "CAN message #" << index_no << " couldn't be found!" << endl;
    return false;
}

void Peripherals::stop_cyclic_sending(CAN_Device::type dev, const int32_t index_no)
{
    for (auto & v : schedules)
    {
        if (v.first == dev && v.second.index_no == index_no)
        {
            v.second.is_running = false;
            cout << "CAN message #" << index_no << " state has been just set to NOT running!" << endl;
        }
    }
}

void Peripherals::delete_can_message(CAN_Device::type dev, const int32_t index_no)
{
    for (auto it = schedules.begin(); it != schedules.end(); ++it)
    {
        if (it->first == dev && it->second.index_no == index_no)
        {
            schedules.erase(it);
            save_schedules();
            return;
        }
    }
    cout << "Couldn't find and delete message for CAN ID:" << (int)dev << " and message id number:" << index_no << endl;
}

bool Peripherals::send_can_frame(canid_t can_id, string data)
{
    return can_controller_instance.send_can_frame(can_id, data);
}

int32_t Peripherals::still_running(CAN_Device::type dev, const int32_t index_no)
{
    for (auto it = schedules.begin(); it != schedules.end(); ++it)
    {
        if (it->first == dev && it->second.index_no == index_no)
        {
            if (it->second.is_running)
            {
                return it->second.cycletime_ms;
            }
            else
            {
                return 0;
            }
        }
    }
    return 0;
}

int Peripherals::get_counter_nibble(const string & msg)
{
    for (uint32_t i = 0; i < msg.length(); ++i)
    {
        if (msg[i] == 'z' || msg[i] == 'Z')
        {
            return i;
        }
    }
    return -1;
}

char Peripherals::get_ascii_nibble(int z) {
    switch (z) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            return '0' + z;
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            return 'A' + z - 10; // go figure.
        default:
            return '0';
    }
}

void Peripherals::message_sender(CAN_Message msg, CAN_Device::type dev)
{
    int64_t elapsed = 0;
    int64_t interval = msg.cycletime_ms;

    uint8_t z_counter = 0;
    int i = get_counter_nibble(msg.data);
    cout << dec << "counter nibble retrieved: " << (int)i << endl;
    if (i > 0) {
#ifdef DEBUG_CAN_EXT
        cout << dec << "Message contain a counter at position: " << (int)i << endl;
#endif
    }

    string msg_copy = msg.data;

    while (1)
    {
#ifdef DEBUG_CAN_EXT
        cout << "Message is still running - sending message..." << endl;
#endif

        if (i > 0) {
            msg_copy[i] = get_ascii_nibble(z_counter);
#ifdef DEBUG_CAN_EXT
            cout << "Sending: " << msg_copy << endl;
#endif
            z_counter++;
            if (z_counter > 14) { // the counter is from 0 to 14 only. never send 15.
                z_counter = 0;
            }
        } else {
#ifdef DEBUG_CAN_EXT
           cout << hex << "Sending: " << msg_copy << endl;
#endif
        }

        ext_can_controller_instance.send_can_frame(msg.msg_id, msg_copy, (uint8_t)dev);

#ifdef DEBUG_CAN_EXT
        cout << dec << "Sleeping for " << (int)interval << " milliseconds." << endl;
#endif
        std::this_thread::sleep_for(std::chrono::milliseconds(interval));

        // Re-assessing
        elapsed += interval;
        if (elapsed > CYCLIC_MSG_REASSESSMENT_INTERVAL_MS)
        {
            elapsed = 0;
            interval = still_running(dev, msg.index_no);
            if (interval == 0)
            {
                cout << "No longer running. killing msg sender thread..." << endl;
                break;
            }
        }
    }
    // Thread handling
    {
        lock_guard<mutex> lock(msg_thread_launcher_mutex);
        auto entry = make_pair(dev,msg.index_no);
        auto it = msg_sender_tasks.find(entry);
        if (it != msg_sender_tasks.end())
        {
            cout << "Releasing thread token for dev: " << dev << " msg_id: " << msg.msg_id << "..." << endl;
            msg_sender_tasks.erase(it);
        }
        else
        {
            cout << "Oops! Couldn't release the thread token for dev: " << dev << " msg_id: " << msg.msg_id << ", as it didn't exist in the set." << endl;
        }
    }
}

void Peripherals::set_all_clamps(const bool state) {
    testbench_controller_instance.set_global_clamps(state, state, state);
}

void Peripherals::set_clamp30(const bool state) {
    testbench_controller_instance.set_global_clamp_30(state);
}

void Peripherals::set_clamp30b(const bool state) {
    testbench_controller_instance.set_global_clamp_30b(state);
}

void Peripherals::set_clamp30f(const bool state) {
    testbench_controller_instance.set_global_clamp_30f(state);
}

bool Peripherals::get_clamp30() {
    return testbench_controller_instance.get_global_clamp_30();
}

bool Peripherals::get_clamp30b() {
    return testbench_controller_instance.get_global_clamp_30b();
}

bool Peripherals::get_clamp30f() {
    return testbench_controller_instance.get_global_clamp_30f();
}

void Peripherals::create_dir(string dir) {
    const static mode_t mode = 0755;
    struct stat dirStat;
    if ((stat(dir.c_str(), &dirStat) == -1) || !S_ISDIR(dirStat.st_mode)){
        if( 0 != mkdir(dir.c_str(), mode)) {
            cout << "Cannot create directory " << dir << ". Reason: "<< errno << " -> " << strerror(errno) << endl;
        }else{
            cout << "Directory " << dir << " has been created." << endl;
        }
    }
}

bool Peripherals::is_ruko() {
    return testbench_controller_instance.is_ruko();
}
void Peripherals::trigger_button(uint8_t id) {
    switch(id) {
        case 1: {
            ext_can_controller_instance.send_can_frame(0x1F780009U, "3F01000000000000", 1);
            ext_can_controller_instance.send_can_frame(0x1F780009U, "7F7F000000000000", 1);
        }
        break;
    }
}
} // namespace peripherals

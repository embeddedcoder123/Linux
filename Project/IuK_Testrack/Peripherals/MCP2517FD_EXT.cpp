#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <iomanip>
#include <sys/epoll.h>
#include <linux/can/raw.h>
#include <linux/can/error.h>
#include <cstdint>
#include <iostream>
#include <vector>
#include <sstream>
#include <chrono>
#include <errno.h>

#include "../common/exec.h"
#include "../include/json/json.hpp"
#include "../common/services_ports.h"
#include "can_error_parser.h"

#include "MCP2517FD_EXT.h"

#define CAN_BITRATE   "500000"
#define CAN_DBITRATE  "2000000"


#define SLEEP                       0xFF
#define KOM_PARKING_BN_NOK          1
#define KOM_PARKING_BN_OK           2
#define CUSTOMER_NOT_IN_VEHICLE     3
#define LIVING                      4
#define PAD                         5
#define CREATE_DRIVING_READINESS    6
#define DRIVING                     7
#define END_DRIVING_READINESS       8

#define CAN0 0
#define CAN1 1
#define CAN2 2
#define CAN3 3

#define EID_MASK 0x80000000
#define MAX_SID  0x7FF
#define DEVICE_CONNECTED_BIT       0x40
#define UMESS_BIT                  0x04

// IuK CAN frames
#define CON_VEH         0x3c
#define CAN_IPB_2       0x114

#define ST_DRVG_RDI_MSG_ID         0x64
#define NM_MSG_ID                  0x510

#define EDIABAS_MSG_ID             0x6F1
#define EDIABAS_RES_MSG_ID         0x610
#define EDIABAS_RES_MSG_MIX_ADD    0xF1
#define EDIABAS_RES_MSG_POS_LENGHT 0x04
#define EDIABAS_RES_MSG_NEG_LENGHT 0x03

using namespace std;
using namespace common;
using namespace std::chrono;
using json = nlohmann::json;

namespace mcp2517fd_ext {

namespace pwfled {
    const static string OFF = "off";
    const static string RED = "red";
    const static string YELLOW = "yellow";
    const static string GREEN = "green";
}

namespace pwfname {
    const static string PARKEN = "parken";
    const static string WOHNEN = "wohnen";
    const static string FAHREN = "fahren";
}

namespace pwfled {
    enum pwfLed {
        PARKEN  = 0,
        WOHNEN  = 1,
        FAHREN  = 2
    };
}

static const map<uint8_t, pair<uint8_t, tuple<string, string, string>>> pwfSp21 =
    {
/*SLEEP*/                   { 0xFF, { SLEEP,                    { pwfled::OFF,    pwfled::OFF,    pwfled::OFF}}},
/*KOM_PARKING_BN_NOK*/      { 0x01, { KOM_PARKING_BN_NOK,       { pwfled::RED,    pwfled::OFF,    pwfled::OFF}}},
/*KOM_PARKING_BN_OK*/       { 0x02, { KOM_PARKING_BN_OK,        { pwfled::GREEN,  pwfled::OFF,    pwfled::OFF}}},
/*CUSTOMER_NOT_IN_VEHICLE*/ { 0x03, { CUSTOMER_NOT_IN_VEHICLE,  { pwfled::YELLOW, pwfled::OFF,    pwfled::OFF}}},
/*LIVING*/                  { 0x05, { LIVING,                   { pwfled::OFF,    pwfled::GREEN,  pwfled::OFF}}},
/*PAD*/                     { 0x07, { PAD,                      { pwfled::YELLOW, pwfled::YELLOW, pwfled::YELLOW}}},
/*CREATE_DRIVING_READINESS*/{ 0x08, { CREATE_DRIVING_READINESS, { pwfled::OFF,    pwfled::GREEN,  pwfled::YELLOW}}},
/*DRIVING*/                 { 0x0A, { DRIVING,                  { pwfled::OFF,    pwfled::OFF,    pwfled::GREEN}}},
/*END_DRIVING_READINESS*/   { 0x0C, { END_DRIVING_READINESS,    { pwfled::OFF,    pwfled::YELLOW, pwfled::GREEN}}},
    };

static const tuple<string, string, string> pwfUndefined = { pwfled::RED, pwfled::RED, pwfled::RED};

void TpRespParser::update(struct can_frame frame)
{
    if ((frame.can_id == EDIABAS_RES_MSG_ID)
        && (frame.data[0] == EDIABAS_RES_MSG_MIX_ADD)
        && (frame.data[1] + 2 == frame.can_dlc)) {
        isUpdated = true;
        isPositive = frame.data[1] == EDIABAS_RES_MSG_POS_LENGHT;
        value = frame.data[frame.can_dlc-1];
    }
}


MCP2517FD_EXT::MCP2517FD_EXT():
      ioexp_controller_instance(IoExpanderLogic::get_instance()),
      kline_controller_instance(kline::KLINE::get_instance()),
      check_pwf_alive(&MCP2517FD_EXT::pwf_alive, this),
      request_drive_thread(&MCP2517FD_EXT::request_pwf_drive_loop, this)
{
    pwfMap = pwfSp21;
    cout << __func__ << " - setting pwf code to sleep" << endl;
    pwfcode = SLEEP;

    for (uint8_t i = 0; i < EFUSE_SIGNAL_ARRAY_SIZE; i++)
        efuse_signal_current_value[i] = 0;

    vector<struct can_filter> filters;
    struct can_filter filter_node;
    filter_node.can_id   = CON_VEH;
    filter_node.can_mask = CAN_SFF_MASK;
    filters.push_back(filter_node);
    filter_node.can_id   = EDIABAS_RES_MSG_ID;
    filter_node.can_mask = CAN_SFF_MASK;
    filters.push_back(filter_node);
    filter_node.can_id   = NM_MSG_ID;
    filter_node.can_mask = CAN_SFF_MASK;
    filters.push_back(filter_node);
    filter_node.can_id   = CAN_IPB_2;
    filter_node.can_mask = CAN_SFF_MASK;
    filters.push_back(filter_node);

    can_vector.push_back(CanDriver(CAN0_SPI, filters, CAN_BITRATE));
    can_vector.push_back(CanDriver(CAN1_SPI, filters, CAN_BITRATE));
    can_vector.push_back(CanDriver(CAN2_SPI, filters, CAN_BITRATE));
    can_vector.push_back(CanDriver(CAN3_SPI, filters, CAN_BITRATE, CAN_DBITRATE));

    th_mainloop = thread(&MCP2517FD_EXT::mainloop, this);
}

MCP2517FD_EXT& MCP2517FD_EXT::get_instance()
{
    static MCP2517FD_EXT instance;
    return instance;
}

tuple<string, string, string> MCP2517FD_EXT::get_pwf_led(const uint8_t code) {
    tuple<string, string, string> result = pwfUndefined;
    auto item = pwfMap.find(code);
    if(pwfMap.end() != item){
        result = item->second.second;
    }
    return result;
}

string MCP2517FD_EXT::get_pwf_led() {
    json pwfResponse;
    tuple<string, string, string> leds = get_pwf_led(pwfcode);
    pwfResponse[pwfname::PARKEN] = get<pwfled::PARKEN>(leds);
    pwfResponse[pwfname::WOHNEN] = get<pwfled::WOHNEN>(leds);
    pwfResponse[pwfname::FAHREN] = get<pwfled::FAHREN>(leds);
    return pwfResponse.dump(4);
}

int MCP2517FD_EXT::get_pwf_state(const uint8_t code) {
    int result = 0xF0;
    auto item = pwfMap.find(code);
    if(pwfMap.end() != item){
        result = item->second.first;
    }
    return result;
}

uint8_t MCP2517FD_EXT::get_pwf_code(const uint8_t state) {
    int result = 0xF0;
    for(auto &item : pwfMap) {
        if(state == item.second.first){
            result = item.first;
            break;
        }
    }
    return result;
}

void MCP2517FD_EXT::pwf_alive()
{
    while(1)
   {
       if(was_update) {
           was_update = false;
           if (stopped_pwf_receiving) {
                cout << "[PWF][pwf_alive] Start receiving PWF status frame" << endl;
                stopped_pwf_receiving = false;
            }
       } else if (!stopped_pwf_receiving) {
            stopped_pwf_receiving = true;
            pwfcode = get_pwf_code(SLEEP);
            cout << "[PWF][pwf_alive] Stop receiving PWF status frame" << endl;
       }
       usleep(500000);
   }
}

void MCP2517FD_EXT::request_pwf_drive_loop()
{
    if(ioexp_controller_instance.is_sp25()){
        return;
    }
    static char ae_can_msg_payload_default[] = {0,0,1,0,0,0,0,0};
    static char ae_can_msg_payload_driving[] = {0,0,2,0,0,0,0,0};

    while(1)
    {
        if(request_pwf_drive)
        {
            uint64_t ms_now = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
            if (last_nm_timestamp != 0 && ms_now - last_nm_timestamp > 600)
            {
                request_pwf_count = 0;
                request_pwf_drive = false;
                current_pwf_drive_payload_in_use = ST_DRVG_RDI_DRV_DEFAULT;
                cout << "[MCP2517FD_EXT] No NM message arrived within 600ms, deactivating the sending of cyclic PWF Driving..." << endl;
            } else {
                switch(current_pwf_drive_payload_in_use)
                {
                    case ST_DRVG_RDI_DRV_DEFAULT:
                        send_can_frame(ST_DRVG_RDI_MSG_ID, sizeof(ae_can_msg_payload_default), ae_can_msg_payload_default, CAN3);
                    break;
                    case ST_DRVG_RDI_DRV_DRIVING_MODE:
                        send_can_frame(ST_DRVG_RDI_MSG_ID, sizeof(ae_can_msg_payload_driving), ae_can_msg_payload_driving, CAN3);
                    break;
                    default:
                        cout << "[MCP2517FD_EXT] Wrong payload code selected. Revise code!" << endl;
                }
            }
        }
        usleep(100000); //100ms
    }
}

bool MCP2517FD_EXT::send_can_frame(canid_t can_id, string hex_chars, uint8_t dev)
{
    if (!Peripherals::get_instance().get_clamp30()) {
#ifdef DEBUG_CAN
        cout << "[EXTERNAL CAN" << (int)dev << "] Clamp 30 is off! Skipping sending CAN frame... " << endl;
#endif
        return false;
    }

    if (hex_chars.length()%2 == 1) {
        hex_chars = hex_chars.append("0");
    }

    istringstream hex_chars_stream(hex_chars);
    vector<char> bytes;

    char c = 0;
    char acc = 0;
    uint8_t idx = 0;
    uint8_t len = 0;
    while (hex_chars_stream >> std::hex >> c)
    {
        if (c >= 0 && c <= 9) {
            c = c - 48;
        } else if (c >= 'A' && c <= 'F') {
            c = c - 65 + 10; // A = 10 / 65 = ASCII offset 'A'
        } else if (c >= 'a' && c <= 'f') {
            c = c - 97 + 10; // a = 10 / 976= ASCII offset for char 'a'
        }

        if (idx % 2 == 0)
        {
            acc = c;
            acc <<= 4;
        } else {
            acc |= c & 0x0f;
            bytes.push_back(acc);
            acc = 0;
            len++;
        }
        idx++;
    }

    char * payload = reinterpret_cast<char*>(bytes.data());

    if (dev < NMB_EXT_CANS) {
        send_can_frame(can_id, len, payload, dev);
    } else {
        cout << "[WARNING] Unmapped CAN device. It should be CAN0-CAN3" << endl;
        return false;
    }
    return true;
}

bool MCP2517FD_EXT::send_can_frame(canid_t can_id, uint8_t msg_size, char * data, uint8_t dev)
{
    if (!Peripherals::get_instance().get_clamp30()) {
        return false;
    }
    can_vector[dev].send_frame(can_id, msg_size, data);
	return true;
}

void MCP2517FD_EXT::print_raw_msg(struct canfd_frame frame, uint8_t dev)
{
    lock_guard<mutex> lock(stdout_mutex);

    printf("[ CAN%d ]", dev);
    printf("[ ");
    for (int i = 0; i < frame.len; i++)
        printf("%02X ",frame.data[i]);
    printf("]\r\n");
}

void MCP2517FD_EXT::print_raw_msg(struct can_frame frame, uint8_t dev)
{
    lock_guard<mutex> lock(stdout_mutex);

    printf("[ CAN%d, CAN ID: %d ]", dev, frame.can_id);
    printf("[ ");
    for (int i = 0; i < frame.can_dlc; i++)
        printf("%02X ",frame.data[i]);
    printf("]\r\n");
}

void MCP2517FD_EXT::parse_can_frame(struct canfd_frame frame, uint8_t dev)
{
#ifdef DEBUG_CAN
    print_raw_msg(frame, dev);
#endif
}

void MCP2517FD_EXT::parse_can_frame(struct can_frame frame, uint8_t dev)
{
    // The only can which delivers PWF state is CAN1
    switch (frame.can_id)
    {
        case CON_VEH:
            parse_pwf_message(frame);
        break;
        case EDIABAS_RES_MSG_ID:
            pwf_ediabas_resp.update(frame);
        break;
        case CAN_IPB_2:
           parse_vehicle_state_message(frame);
        break;
        case NM_MSG_ID:
            parse_network_management_message(frame);
        break;
        default:
#ifdef DEBUG_CAN
            print_raw_msg(frame, dev);
#endif
        break;
    }
}

void MCP2517FD_EXT::parse_vehicle_state_message(struct can_frame frame)
{
    was_update = true;
    uint8_t retrieved_pwf_code = frame.data[0]&0x0F;

    if((retrieved_pwf_code == get_pwf_code(PAD)) || (retrieved_pwf_code == get_pwf_code(DRIVING))) {
        kline_controller_instance.start_loop();
    } else {
        kline_controller_instance.stop_loop();
    }

    if (retrieved_pwf_code != pwfcode) {
        cout << dec << "[PWF][CAN] Changed state to: " << (int)retrieved_pwf_code << endl;
        pwfcode = retrieved_pwf_code;
    }
}    

void MCP2517FD_EXT::send_sst_pulse()
{
    ioexp_controller_instance.send_pulse(0, 7, 100);
}

void MCP2517FD_EXT::send_3_sst_pulses()
{
    ioexp_controller_instance.send_pulse(0, 7, 100);
    usleep(200000);
    ioexp_controller_instance.send_pulse(0, 7, 100);
    usleep(200000);
    ioexp_controller_instance.send_pulse(0, 7, 100);
    usleep(100000);
}


void MCP2517FD_EXT::start_stop_launcher()
{
    pwf_override_eds_state();

    switch(get_pwf_state(pwfcode))
    {
        case LIVING:
            set_pwf_flow_launcher(get_pwf_code(DRIVING));
            break;
        default:
            set_pwf_flow_launcher(get_pwf_code(LIVING));
            break;
    }
}

bool MCP2517FD_EXT::set_pwf_flow_launcher(uint8_t code)
{
    cout << "Starting PWF code: " << (int)code << endl;
    if (code == pwfcode)
    {
        cout << "PWF is already in intended mode: " << (int)pwfcode << "! Skipping..." << endl;
        return false;
    }

    lock_guard<mutex> lock(pwfmutex);
    if (!is_pwf_running)
    {
        is_pwf_running = true;
        cout << "Creating PWF flow thread..." << endl;
        thread t(&MCP2517FD_EXT::pwf_thread, this, code);
        t.detach();
        return true;
    }
    else
    {
        cout << "PWF thread on going, cannot create new one!" << endl;
        return false;
    }
}

uint8_t MCP2517FD_EXT::get_pwf()
{
    return pwfcode;
}

bool MCP2517FD_EXT::get_pwf_aliveStatus()
{
    return !stopped_pwf_receiving;
}

void MCP2517FD_EXT::pwf_thread(int code)
{
    try {
        pwf_state_machine(code);
        cout << "Unlocking PWF flow mutex..." << endl;
    } catch (...) {
        cout << "PWF state machine throws exception. Unlocking PWF flow mutex..." << endl;
    }
    is_pwf_running = false;
}

bool MCP2517FD_EXT::pwf_send_request(int code, uint8_t repeats)
{
    for(;repeats > 0; --repeats)
    {
        pwf_ediabas_resp.reset();
        send_ediabas(code);
        usleep(500000);
        if(pwf_ediabas_resp.is_updated())
        {
            if(pwf_ediabas_resp.is_positive())
            {
                cout << "Ediabas response positive with value: " << hex << (int)pwf_ediabas_resp.get_value()  << dec << endl;
                break;
            }
            else
            {
                cout << "Ediabas response negative with value: " << hex << (int)pwf_ediabas_resp.get_value() << dec << endl;
            }
        }
    }
    return repeats > 0;
}

void MCP2517FD_EXT::send_ediabas(int code) {
    cout << "[EDIABAS] send" << hex << code << endl;
    switch(get_pwf_state(code))
    {
        case KOM_PARKING_BN_OK:
            {
                char msg1[] = {(char)0x10, (char)0x10, (char)0x07, (char)0x31, (char)0x01, (char)0x10, (char)0x31, (char)0x02};
                char msg2[] = {(char)0x10, (char)0x21, (char)0x02, (char)0xD9};
                send_can_frame(EDIABAS_MSG_ID, 8, msg1, CAN2);
                usleep(50000); //50ms
                send_can_frame(EDIABAS_MSG_ID, 4, msg2, CAN2);
            }
            break;
        case CUSTOMER_NOT_IN_VEHICLE:
            {
                char msg1[] = {(char)0x10, (char)0x10, (char)0x07, (char)0x31, (char)0x01, (char)0x10, (char)0x31, (char)0x03};
                char msg2[] = {(char)0x10, (char)0x21, (char)0x03, (char)0x88};
                send_can_frame(EDIABAS_MSG_ID, 8, msg1, CAN2);
                usleep(50000); //50ms
                send_can_frame(EDIABAS_MSG_ID, 4, msg2, CAN2);
            }
            break;
        case LIVING:
            {
                char msg1[] = {(char)0x10, (char)0x10, (char)0x07, (char)0x31, (char)0x01, (char)0x10, (char)0x31, (char)0x05};
                char msg2[] = {(char)0x10, (char)0x21, (char)0x05, (char)0x73};
                send_can_frame(EDIABAS_MSG_ID, 8, msg1, CAN2);
                usleep(50000); //50ms
                send_can_frame(EDIABAS_MSG_ID, 4, msg2, CAN2);
            }
            break;
        case PAD:
            {
                char msg1[] = {(char)0x10, (char)0x10, (char)0x07, (char)0x31, (char)0x01, (char)0x10, (char)0x31, (char)0x07};
                char msg2[] = {(char)0x10, (char)0x21, (char)0x07, (char)0xD1};
                send_can_frame(EDIABAS_MSG_ID, 8, msg1, CAN2);
                usleep(50000); //50ms
                send_can_frame(EDIABAS_MSG_ID, 4, msg2, CAN2);
            }
            break;
    }
}

void MCP2517FD_EXT::pwf_sleep(int code)
{
    //4 times as in spec
    for(uint8_t repeat = 4;repeat > 0; --repeat)
    {
        send_sst_pulse();
        usleep(100000); //100ms
        if(get_pwf_state(pwfcode) == LIVING){
            break;
        }
    }
    if((get_pwf_state(pwfcode) == LIVING) && (get_pwf_state(code) != LIVING))
    {
        pwf_send_request(code, 10);
    }
}

void MCP2517FD_EXT::pwf_general_change(int code) {
    cout << "pwf_general_change: " << (int)code << " current code: " << (int)pwfcode << endl;
    switch(get_pwf_state(code))
    {
        case DRIVING:
        {
            if (get_pwf_state(pwfcode) == PAD)
            {
                current_pwf_drive_payload_in_use = ST_DRVG_RDI_DRV_DRIVING_MODE;
                request_pwf_drive = true;
            }
            else if(pwf_send_request(get_pwf_code(PAD), 10))
            {
                current_pwf_drive_payload_in_use = ST_DRVG_RDI_DRV_DRIVING_MODE;
                request_pwf_drive = true;
            }
        }
        break;
        case PAD:
        case KOM_PARKING_BN_OK:
        case CUSTOMER_NOT_IN_VEHICLE:
        case LIVING:
        {
            pwf_send_request(code, 10);
        }
        break;
        case SLEEP:
        {
            pwf_sleep(code);
        }
        break;
        default:
            break;
    }
}

void MCP2517FD_EXT::pwf_driving(int code)
{
    cout << "pwf_driving: " << code << " current code: " << pwfcode << endl;
    if(get_pwf_state(code) == DRIVING){
        return;
    }

    current_pwf_drive_payload_in_use = ST_DRVG_RDI_DRV_DEFAULT;
    request_pwf_drive = true;

    //4 times as in spec
    for(uint8_t repeat = 4; repeat > 0; --repeat)
    {
        usleep(50000); //50ms
        if(get_pwf_state(pwfcode) == END_DRIVING_READINESS){
            break;
        }
    }
    if(get_pwf_state(pwfcode) == END_DRIVING_READINESS && pwf_send_request(get_pwf_code(PAD), 10) && (get_pwf_state(code) != PAD))
    {
        pwf_general_change(code);
    }
}

void MCP2517FD_EXT::pwf_override_eds_state()
{
    // Extra fix for corner case when pwf is stuck in "END_DRIVING_READINESS"
    // So it will attempt to get out of that state first, to then operate the
    // intended pwf state.
    if (get_pwf_state(pwfcode) == END_DRIVING_READINESS)
    {
        current_pwf_drive_payload_in_use = ST_DRVG_RDI_DRV_DRIVING_MODE;
        request_pwf_drive = true;
        usleep(500000); //500ms
    }
}

void MCP2517FD_EXT::pwf_state_machine(int code)
{
    cout << "[SP21] pwf_state_machine - intended code: " << code << " current code: " << pwfcode << endl;

    pwf_override_eds_state(); // Only SP21

    switch(get_pwf_state(pwfcode))
    {
        case DRIVING:
        {
            pwf_driving(code);
        }
        break;
        case SLEEP:
        {
            pwf_sleep(code);
        }
        break;
        default:
        {
            pwf_general_change(code);
        }
        break;
    }
}

void MCP2517FD_EXT::parse_pwf_message(struct can_frame frame)
{
    was_update = true;

    uint8_t retrieved_pwf_code = frame.data[6]&0x0F;

    if (retrieved_pwf_code == pwfcode) return;
    cout << dec << "[PWF][CAN] Changed state to: " << (int)retrieved_pwf_code << endl;

    pwfcode = retrieved_pwf_code;
}

void MCP2517FD_EXT::parse_network_management_message(struct can_frame frame)
{
    if (frame.can_dlc != 8) return;

    /*
    To change to the "driving" state, the rack must send the defined message cyclically.

    The rack must not have a negative effect on the vehicle state management, e.g. sleep behavior. This means that the rack may only transmit
    under certain conditions.

    For this purpose, the rack must evaluate the cyclic NM (network management) message with CAN ID 0x510 sent with 100 ms by the central ECU.
    (To check a valid message, the first two bytes of the payload must also be evaluated: Byte0 = 40h, Byte1 = 10h. e.g. (x): 0x510 40 10 xx xx xx xx xx xx)

    The following buses are to be evaluated:
    a)	SP21: IuK CAN
    b)	EES25: IPB_2 CAN (Not implemented yet)

    Function

    a)	Active condition for general cyclic transmission "Request PWF drive":
    The rack has received the message 0x510 on the corresponding CAN at least 3 times in succession (approx. 300 ms) AND the
    first two bytes each corresponding to the expected values.

    b)	Stop- condition to suspend the sending of "Request PWF driving":
    The rack has not received message 0x510 within 600 ms or has received an invalid message (byte0 and byte1).

    The above function is generally active as soon as the rack is powered up and ready for operation. This is also independent of clamp mode

    Default content of the "Request PWF drive" sent by the rack after startup: "No drive ready".*/

    if (frame.data[0] == 0x40 && frame.data[1] == 0x10)
    {
        last_nm_timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
        if (request_pwf_count < 3)
        {
            request_pwf_count++;
        }
        else
        {
            request_pwf_drive = true;
        }
     }
    else
    {
        request_pwf_drive = false;
        current_pwf_drive_payload_in_use = ST_DRVG_RDI_DRV_DEFAULT;
        request_pwf_count = 0;
        cout << "[MCP2517FD_EXT] Invalid NM Msg received. Disabling cyclic sending of pwf drive!" << endl;
    }
}

bool MCP2517FD_EXT::is_can_dev_fd(uint8_t dev)
{
    return (dev < NMB_EXT_CANS) ? can_is_fd[dev] : false;
}

string MCP2517FD_EXT::get_pwf_name()
{
    switch (pwfcode)
    {
      case 0:
        return "No Comm.";
      case 1:
        return "Parking NOK";
      case 2:
        return "Parking OK";
      case 3:
        return "Standstill";
      case 4:
        return "State (4h)";
      case 5:
        return "Living";
      case 6:
        return "State (6h)";
      case 7:
        return "PAD";
      case 8:
        return "Start Driving";
      case 9:
        return "State (9h)";
      case 10:
        return "Driving";
      case 11:
        return "State (Bh)";
      case 12:
        return "End Driving";
      case 13:
        return "State (Dh)";
      case 14:
        return "State (Eh)";
      case 15:
        return "State (Fh)";
      default:      
        return "---";
    }
}

void MCP2517FD_EXT::mainloop()
{
    int epoll_fd;
    struct canfd_frame can_frame_fd;
    struct can_frame can_frame;
    struct epoll_event ev;
    struct epoll_event events[NMB_EXT_CANS];
    int dev;
    time_t last_rx_time[NMB_EXT_CANS];
    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        std::cout<<__func__<<" Error: epoll_create failed!"<<std::endl;
        return;
    }else{
        std::cout<<__func__<<" epoll_create successfully!"<<std::endl;
    }
    
    for(int i = 0; i< NMB_EXT_CANS; i++){
        last_rx_time[i] = time(NULL);
        ev.data.fd = can_vector[i].get_socket_fd();
        ev.events = EPOLLIN;
        if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, can_vector[i].get_socket_fd(), &ev) == -1) {
            std::cout<<__func__<<" Error: failed to add socket to epoll for [can"<<i<<"]."<<std::endl;
            close(epoll_fd);
            return;
        }
    }
    sleep(1); 

    
    while (1) {
        int nfds = epoll_wait(epoll_fd, events, NMB_EXT_CANS, 1000); // timeout 1 sec. 
        if (nfds == -1) {
            std::cout<<__func__<<" Error: epoll_waiting!"<<std::endl;
            continue;
        }
        
        if (nfds == 0 && Peripherals::get_instance().get_clamp30()) {
            for (int dev = 0; dev < NMB_EXT_CANS; dev++) {
                if ((time(NULL) - last_rx_time[dev]) >= 20) {
                    std::cout << " [External CAN] CAN" << dev << " reached timeout 20s" << std::endl;
                    // if (!reset_can_driver(dev, epoll_fd)) return;
                    last_rx_time[dev] = time(NULL);
                }
            }
           // continue; 
        }
            for (int i = 0; i < nfds; ++i)
            {
                for (dev = 0; (dev < NMB_EXT_CANS) && (can_vector[dev].get_socket_fd() != events[i].data.fd); dev++)
                {
                }

                if (dev == NMB_EXT_CANS)
                {
                    std::cout << __func__ << " Error: fd not found in can_vector" << std::endl;
                    continue;
                }

                if (events[i].events & (EPOLLERR | EPOLLHUP))
                {
                    if (!reset_can_driver(dev, epoll_fd))
                        return;
                }
                else
                {
                    try {
                    if (can_vector[dev].is_fd()) {
                        if (can_vector[dev].recive_frame(can_frame_fd)) {
                            last_rx_time[dev] = time(NULL);
                            parse_can_frame(can_frame_fd, dev);
                        }
                        else{
                            std::cout<< __func__ <<" can_fd failed to recieved."<<std::endl;
                            if (!reset_can_driver(dev, epoll_fd)) return;
                        }
                    } else {
                        if (can_vector[dev].recive_frame(can_frame)) {
                            last_rx_time[dev] = time(NULL);
                            parse_can_frame(can_frame, dev);
                        }
                        else{
                            std::cout<< __func__ <<" can failed to recieved."<<std::endl;
                            if (!reset_can_driver(dev, epoll_fd)) return;
                        }
                    }
                } catch (...) {
                    cout << dec << "[EXTERNAL CAN" << (int)dev
                            << "] Exception occurred while reading frames!" << endl;
                }
            }
        }
        }

    close(epoll_fd);
}

bool MCP2517FD_EXT::reset_can_driver(uint8_t dev, int epoll_fd) {
    struct epoll_event ev;
    ev.data.fd = can_vector[dev].get_socket_fd();
    ev.events = EPOLLIN | EPOLLERR | EPOLLHUP;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, can_vector[dev].get_socket_fd(), &ev) == -1) {
        std::cout << __func__ << " Error: failed to add socket to epoll for [can" << static_cast<int>(dev) << "]."<<std::endl;
        // close(epoll_fd); 
        // return false;
    }
    std::cout << __func__ << " reset triggered for dev: " << static_cast<int>(dev) << std::endl;
    can_vector[dev].reset();
    
    ev.data.fd = can_vector[dev].get_socket_fd();
    ev.events = EPOLLIN | EPOLLERR | EPOLLHUP;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, can_vector[dev].get_socket_fd(), &ev) == -1) {
        std::cout << __func__ << " Error: failed to add socket to epoll for [can" << static_cast<int>(dev) << "]." << std::endl;
        close(epoll_fd);
        return false;
    }
    return true;
}

} // namespace

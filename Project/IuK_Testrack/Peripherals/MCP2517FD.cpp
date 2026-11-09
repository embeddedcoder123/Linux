#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <linux/can/raw.h>
#include <cstdint>
#include <iostream>
#include <iomanip>
#include <vector>
#include <sstream>
#include <map>
#include <chrono>
#include <sys/epoll.h>
#include "ioexpanderlogic.h"
#include "../common/exec.h"
#include "MCP2517FD.h"

#include <bitset>

#define HEARTBEAT_FREQ_MS 5000
#define HEARTBEAT_TIMEOUT_MS 520

#define CAN_SPI         "spi1.2"
#define CAN_BITRATE     "500000"
#define CAN_DBITRATE    "1000000"

#define PORT_DATA_MASK  0b11111111
#define CLAMPS_MASK     0b11111000
#define POWER_CODE_MASK 0b11000111
#define ON_OFF_MASK     0b10000000

#define EEPROM_READ_PAYLOAD_SIZE  64

#define PORT_ON_OFF_BIT 0x40

//#define DEBUG_CAN

using namespace std;
using namespace common;
using namespace ioexpanderlogic;
using namespace std::chrono;

namespace mcp2517fd {

MCP2517FD::MCP2517FD() : Ican_driver(CAN_SPI, filters, CAN_BITRATE, CAN_DBITRATE),
                         t1(&MCP2517FD::mainloop, this), t2(&MCP2517FD::heartbeat_loop, this),
                         t3(&MCP2517FD::error_recovery_loop, this),/*t4(&MCP2517FD::init_clamps_loop, this)*/
                         t5(&MCP2517FD::hb_watchdog_loop, this) {}

MCP2517FD& MCP2517FD::get_instance()
{
    static MCP2517FD instance;
    return instance;
}

void MCP2517FD::hb_watchdog_loop()
{
    while(1)
    {
        for (int i = 0; i < _slaves_number; i++)
        {
            if (can_slaves[i].assigned)
            {
                uint64_t ms_now = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
                if (can_slaves[i].timestamp != 0 && ms_now - can_slaves[i].timestamp > HEARTBEAT_TIMEOUT_MS)
                {
                    can_slaves[i].timestamp = 0;
                    set_can_id_assigned(can_slaves[i].id, false);
                }
            }
        }
        usleep(50000); //50ms
    }
}

void MCP2517FD::set_timestamp(uint8_t can_id)
{
    for (int i = 0; i < _slaves_number; i++)
    {
        if (can_slaves[i].id == can_id)
        {
            can_slaves[i].timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
            break;
        }
    }
}


void MCP2517FD::restart_interface()
{
    cout << exec("ip link set "+string(CAN_IF)+" down") << endl;
    cout << exec("ip link set "+string(CAN_IF)+" type can restart-ms 100") << endl;
    cout << exec("ip link set "+string(CAN_IF)+" up") << endl;
}

bool MCP2517FD::send_can_frame(canid_t can_id, string hex_chars)
{
    if (!initialized) return false;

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
    return send_can_frame(can_id, len, payload);
}

bool MCP2517FD::send_can_frame(canid_t can_id, uint8_t msg_size, char * data)
{
    if (!initialized) return false;
    lock_guard<mutex> lock(send_frame_mutex);

#ifdef DEBUG_CAN
    cout << "Sending CAN FD frame... ";
    printf("CAN ID: 0x%03X / PAYLOAD: ", can_id);
    for (int i = 0; i < msg_size; i++)
	    printf("%02X ",data[i]);
    printf("\r\n");
#endif

    frame.can_id = can_id;
    frame.len = msg_size;
    memcpy(frame.data, data, msg_size);

    // PLS field (bits 0-2)
    // msg_size 1-8   = 000
    // msg_size 9-12  = 001
    // msg_size 13-16 = 010
    // msg_size 17-20 = 011
    // msg_size 21-24 = 100
    // msg_size 25-32 = 101
    // msg_size 33-48 = 110
    // msg_size 49-64 = 111

    frame.data[0] &= ~0xF0;

    if (msg_size <= 8) {
        // no action
    } else if (msg_size >= 9 && msg_size <= 12) {
        frame.data[0] |= 0x10;
    } else if (msg_size >= 13 && msg_size <= 16) {
        frame.data[0] |= 0x20;
    } else if (msg_size >= 17 && msg_size <= 20) {
        frame.data[0] |= 0x30;
    } else if (msg_size >= 21 && msg_size <= 24) {
        frame.data[0] |= 0x40;
    } else if (msg_size >= 25 && msg_size <= 32) {
        frame.data[0] |= 0x50;
    } else if (msg_size >= 33 && msg_size <= 48) {
        frame.data[0] |= 0x60;
    } else if (msg_size >= 49 && msg_size <= 64) {
        frame.data[0] |= 0x70;
    }
    Ican_driver.send_frame(can_id,msg_size,reinterpret_cast<char*>(frame.data));
    return true;
}

void MCP2517FD::print_raw_msg(struct canfd_frame frame)
{
    printf("[ ");
    for (int i = 0; i < frame.len; i++)
        printf("%02X ",frame.data[i]);
    printf("]\r\n");
}

bool MCP2517FD::validate_recipient(uint8_t recipient_id)
{
    if (recipient_id != RASPI_ADDR)
    {
        cout << "[CAN Internal] Recipient address is not this one, so ignoring the frame!" << endl;
        return false;
    }
    return true;
}

bool MCP2517FD::validate_controller(uint8_t controller_id)
{
    if (controller_id == RASPI_ADDR)
    {
        cout << "[CAN Internal] Controller ID is the same as own ID. Maybe a loopback echo response? ignoring the frame!" << endl;
        return false;
    }
    return true;
}

bool MCP2517FD::validate_min_data_length(uint8_t len)
{
    if (frame.len < 10)
    {
        cout << "[CAN Internal] Frame has less bytes than expected (10), so ignoring the frame!" << endl;
        return false;
    }
    return true;
}

bool MCP2517FD::validate_double_3bytes(struct canfd_frame & frame)
{
    // Three initial bytes are repeated. We should ignore

    // Wrong
    // 11 FF F8 [11 FF F8] F8 F8 38 38 F8 F8

    // Correct
    // 11 FF F8            F8 F8 38 38 F8 F8 [F8 00 00]

    if (frame.data[0] == frame.data[3]
        && frame.data[1] == frame.data[4]
        && frame.data[2] == frame.data[5])
    {
        cout << "[CAN Internal] Specific buggy frame with duplicated bytes found. Ignoring..." << endl;
        return false;
    }
    return true;
}

void MCP2517FD::parse_set_port_data_ack(struct canfd_frame frame) {
    std::cout <<"[" << __func__ << "] received set port data ack for port: " << (int)(frame.can_id & 0x0F) << std::endl;
    if(frame.len != 3) {
        std::cout <<"[" << __func__ << " frame payload] invalid frame length: " << (int)frame.len << std::endl;
        return;
    }
    response_data[frame.can_id & 0x0F].first = frame.data[2];
}

void MCP2517FD::parse_set_clamp_mode_ack(struct canfd_frame frame)
{
    get_port_data_async(0x0F,0xFF);
}

void MCP2517FD::parse_set_power_mode_ack(struct canfd_frame frame)
{
    // No logic defined
}

void MCP2517FD::parse_logon_ack(struct canfd_frame frame)
{
    static map<uint8_t,bool> logons;
    int8_t id = frame.can_id & 0x000f;

    if (id != RASPI_ADDR && id != BROADCAST_ADDR && id != SLAVE_INIT_ADDR)
    {
        if (logons.find(id) != logons.end()) {
            cout << "[CAN Internal] FOUND A SECOND LOGON ACK FROM A SLAVE!" << endl;
            return;
        }
        cout << "[CAN Internal] Received logon ack for slave " << (int)id << endl;
        set_can_id_assigned(id, true);
        logons.insert(make_pair(id,true));

        if (frame.len == 2) // check for at least 6 to avoid array overflow. messages are not stable and sometimes come incomplete
        {
            /*
            0  own_controller_activated - is the enable-Pin set to high, which allows controller to logon
            1  next_controller_available - is the next controller in the chain available?
            2  next_controller_activated - Set to 1 after next controller is activated
            3  defined_ID - set Controller ID - defined by RasPi
            4  read_all_ports - set to 1 after all ports, where something is attached, are read once
            5  all_peripherals_init - set to 1 after all peripherals are initialized
            6  online - if all conditions above are met the controller is classified as fully set up, thus online. Unless a reset is requested, this flag won't change, once set
            7  error - try to resolve error
            */

            // LOGON ACK has two bytes of payload. 2nd byte is status "word"
            uint8_t status_word = frame.data[1];

            if (status_word & 0b00000010)
            {

                thread t([=]() {
                    this_thread::sleep_for(chrono::milliseconds(1000));
                    cout << "[CAN Internal] LOGON ACK Mitigation timeout elapsed." << endl;

                    char data[2];
                    data[0] = id;
                    data[1] = 1; //true.
                    if (!send_can_frame((canid_t)CAN_ID_TX_CMD::SET_REMOTE_EN, 2, data))
                    {
                        cout << "[CAN Internal] Failed to send SET_REMOTE_EN message!" << endl;
                    }
                    else
                    {
#ifdef DEBUG_CAN
                        cout << dec << "[CAN Internal] Sent SET_REMOTE_EN message to new assigned slave with CAN id: " << (int)id << endl;
#endif // DEBUG_CAN
                    }
                });
                t.detach();
            }
        }
        else
        {
            cout << dec << "[CAN Internal] Couldn't parse LOGON ACK due to wrong payload size. Expected 2 but got " << frame.len << endl;
        }
    }
}

void MCP2517FD::parse_send_onew_read_general(struct canfd_frame frame)
{
    int8_t id = frame.can_id & 0x000f;

    if (id != RASPI_ADDR && id != BROADCAST_ADDR && id != SLAVE_INIT_ADDR)
    {
        if (frame.len != EEPROM_READ_PAYLOAD_SIZE)
        {
            cout << dec << "[CAN Internal] Wrong payload size for SEND_ONEW_READ_GENERAL message. Expected: " << EEPROM_READ_PAYLOAD_SIZE << " / Got: " << (int)frame.len << endl;
            return;
        }

        uint8_t port = frame.data[1];

        if (frame.data[2] != 's' || frame.data[3] != 'y'|| frame.data[4] != 's')
        {
#ifdef DEBUG_CAN
            cout << dec << "[CAN Internal] Start bytes mismatch. Expected 'sys' / Got: '" << (char)frame.data[0] << (char)frame.data[1] << (char)frame.data[2] << endl;
#endif
            return;
        }

        uint32_t serial_id = frame.data[5];
        serial_id <<= 8;
        serial_id |= frame.data[6];
        serial_id <<= 8;
        serial_id |= frame.data[7];
        serial_id <<= 8;
        serial_id |= frame.data[8];

        uint16_t cable_id = frame.data[9];
        cable_id <<= 8;
        cable_id |= frame.data[10];

        // Read cable data.
        char cablename[40];
        memcpy(cablename,&frame.data[11],40);
        cablename[39] = '\0';

        observers_update_cable_name(id, port, string(cablename), cable_id);
    }
}

void MCP2517FD::parse_heartbeat(struct canfd_frame frame)
{
    int8_t id = frame.can_id & 0x000f;
    static bool mitigated = false;
    static bool timer_dispatched = false;
    if (id == 0)
    {
        int8_t new_id = get_available_can_id();
        if (new_id < 0)
        {
            cout << "[CAN Internal] Received HB from slave with ID:0 but there's no available CAN id to assign!" << endl;
        }
        else
        {
            // BEGIN MITIGATION
            if(!mitigated) {
                if (!timer_dispatched) {
                    thread t([=]() {
                        this_thread::sleep_for(chrono::milliseconds(1000));
                        cout << "[CAN Internal] Mitigation timeout elapsed." << endl;
                        mitigated = true;
                    });
                    t.detach();
                    timer_dispatched = true;
                }
                return;
            }
            // END MITIGATION
            ++_slaves_counter;
            char data[2];
            data[0] = 0x00;
            data[1] = new_id;
            if (!send_can_frame((canid_t)CAN_ID_TX_CMD::LOGON, 2, data))
            {
                cout << "[CAN Internal] Failed to send CAN Logon message!" << endl;
            }
            else
            {
                cout << dec << "[CAN Internal] Sent LOGON message with new assigned CAN id: " << (int)new_id << endl;
            }

            if (!init_daisy_timer_sent) // runs only once. gives initialization a 5 sec timewindow
            {
                init_daisy_timer_sent = true;

                thread t([=]() {
                    this_thread::sleep_for(chrono::milliseconds(5000));
                    cout << "[CAN Internal] 5 seconds since first LOGON has elapsed." << endl;
                    daisy_chain_initialized = true;
                    _slaves_number = _slaves_counter;
                    cout << "Slaves max number: " << (int)_slaves_number << endl;
                });
                t.detach();
            }
        }
    }
    else
    {
        // Parse heartbeats from slaves with assigned ID.
        if (id != RASPI_ADDR && id != BROADCAST_ADDR && id != SLAVE_INIT_ADDR)
        {
            // Just in case the HB came delayed and the internal HB watchdog made the CAN ID available by mistake.
            set_can_id_assigned(id, true);
            set_timestamp(id);

            if (frame.len == 12)
            {
                uint8_t port_enable = frame.data[7];
                uint8_t port_check = frame.data[8];

                /* For all ports, analyse the port data and bit 7=0 and 6=1 then
                   enable the ports if needed (in logic word if PE^PC>0) */

                uint8_t enabling = port_enable^port_check;

                if (enabling > 0x00)
                {
                    cout << "[ HEARTBEAT ] PortEnable XOR PortCheck = " << (int)enabling << endl;
                    set_online_mode_async(id,enabling,enabling);
                }

            }
            else
            {
                cout << "[ HEARTBEAT ] Wrong payload size! (" << (int)frame.len << "!=12)" << endl;
            }
        }
    }
}

void MCP2517FD::parse_can_frame(struct canfd_frame frame)
{
    // lsb 4 bits are the controller id
    switch (frame.can_id & 0xfffffff0) {
        case CAN_ID_RX_CMD::HEARTBEAT:
#ifdef DEBUG_CAN
            cout << "[ HEARTBEAT ][ FROM: " << (frame.can_id & 0x000f) << " ]";
            print_raw_msg(frame);
#endif
            parse_heartbeat(frame);
            observers_update_hb(frame);
        break;
        case CAN_ID_RX_CMD::SEND_PORT_DATA:
#ifdef DEBUG_CAN
            cout << "[ SEND_PORT_DATA_RESPONSE ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
            observers_update(frame);
        break;
        case CAN_ID_RX_CMD::ACK_SET_PORT_DATA:
#ifdef DEBUG_CAN
            cout << "[ SEND_PORT_DATA_ACK ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
            parse_set_port_data_ack(frame);
        break;
        case CAN_ID_RX_CMD::ACK_SET_CLAMP_MODE:
#ifdef DEBUG_CAN
            cout << "[ SET_CLAMP_MODE_ACK ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
            parse_set_clamp_mode_ack(frame);
        break;
        case CAN_ID_RX_CMD::ACK_POWER_MODE:
#ifdef DEBUG_CAN
            cout << "[ SET_POWER_MODE_ACK ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
            parse_set_power_mode_ack(frame);
        break;
        case CAN_ID_RX_CMD::SEND_CLAMP_MODE:
#ifdef DEBUG_CAN
            cout << "[ SEND_CLAMP_MODE_RESPONSE ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
        break;
        case CAN_ID_RX_CMD::SEND_POWER_MODE:
#ifdef DEBUG_CAN
            cout << "[ SEND_POWER_MODE_RESPONSE ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
        break;
        case CAN_ID_RX_CMD::ACK_EN_ECU_PORTS:
#ifdef DEBUG_CAN
            cout << "[ EN_ECU_PORTS_ACK ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
        break;
        case CAN_ID_RX_CMD::ACK_LOGON:
#ifdef DEBUG_CAN
            cout << "[ LOGON_ACK ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
            parse_logon_ack(frame);
        break;

        case CAN_ID_RX_CMD::ACK_SET_REMOTE_EN:
#ifdef DEBUG_CAN
            cout << "[ SET_REMOTE_EN_ACK ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
        break;

        case CAN_ID_RX_CMD::SEND_ONEW_READ_GENERAL:
#ifdef DEBUG_CAN
            cout << "[ SEND_ONEW_READ_GENERAL ][ FROM: " << (frame.can_id & 0x00f) << " ]";
            print_raw_msg(frame);
#endif
            parse_send_onew_read_general(frame);
        break;

        default:
#ifdef DEBUG_CAN
            cout << "[ UNKNOWN/UNMAPPED FRAME ][ CAN ID: " << frame.can_id << "]";
            print_raw_msg(frame);
#endif
       break;
    }
}

bool MCP2517FD::receive_can_frame()
{
    int nbytes;

    cout << "[CAN Internal] Socket listening..." << endl;
    while (1)
    {
        nbytes = read(s, &frame, sizeof(struct canfd_frame));

        if (nbytes < 0) {
            cout << "[CAN Internal] Error while reading from CAN socket!" << endl;
            return false;
        }

        parse_can_frame(frame);
    }

    return true;
}

bool MCP2517FD::get_port_data_async(uint8_t dest_addr, uint8_t ecu_port_map)
{
    return daisy_chain_initialized;
}

bool MCP2517FD::set_port_data_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t *data)
{
    std::cout << __func__ << "[DEBUG] Slave " << (int)dest_addr << " map: " << std::bitset<8>(ecu_port_map) << std::endl;
    if (!initialized) return false;

    char buffer[10];
    buffer[0] = dest_addr;
    buffer[1] = ecu_port_map;

    // mapping of payload
    buffer[2] = data[0];
    buffer[3] = data[1];
    buffer[4] = data[2];
    buffer[5] = data[3];
    buffer[6] = data[4];
    buffer[7] = data[5];
    buffer[8] = data[6];
    buffer[9] = data[7];

    send_can_frame((canid_t)CAN_ID_TX_CMD::SET_PORT_DATA, 10, buffer);

    response_data[dest_addr].first = 0;
    if(!(response_data[dest_addr].second)) {
        response_data[dest_addr].second = true;
        thread t(&MCP2517FD::response_thread, this, dest_addr);
        t.detach();
    }
    return true;
}

void MCP2517FD::response_thread(uint8_t id) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    response_data[id].second = false;
    observers_update_set_port_ack(id, response_data[id].first);
}

bool MCP2517FD::set_clamp_mode_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t *data)
{
    if (!initialized) return false;

    char buffer[10];
    buffer[0] = dest_addr;
    buffer[1] = ecu_port_map;

    // mapping of payload
    buffer[2] = data[0] & CLAMPS_MASK;
    buffer[3] = data[1] & CLAMPS_MASK;
    buffer[4] = data[2] & CLAMPS_MASK;
    buffer[5] = data[3] & CLAMPS_MASK;
    buffer[6] = data[4] & CLAMPS_MASK;
    buffer[7] = data[5] & CLAMPS_MASK;
    buffer[8] = data[6] & CLAMPS_MASK;
    buffer[9] = data[7] & CLAMPS_MASK;

    return send_can_frame((canid_t)CAN_ID_TX_CMD::SET_CLAMP_MODE, 10, buffer);
}

bool MCP2517FD::set_power_mode_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t *data)
{
    if (!initialized) return false;

    char buffer[10];
    buffer[0] = dest_addr;
    buffer[1] = ecu_port_map;

    // mapping of payload
    buffer[2] = data[0] & POWER_CODE_MASK;
    buffer[3] = data[1] & POWER_CODE_MASK;
    buffer[4] = data[2] & POWER_CODE_MASK;
    buffer[5] = data[3] & POWER_CODE_MASK;
    buffer[6] = data[4] & POWER_CODE_MASK;
    buffer[7] = data[5] & POWER_CODE_MASK;
    buffer[8] = data[6] & POWER_CODE_MASK;
    buffer[9] = data[7] & POWER_CODE_MASK;

    return send_can_frame((canid_t)CAN_ID_TX_CMD::SET_POWER_MODE, 10, buffer);
}

bool MCP2517FD::set_online_mode_async(uint8_t dest_addr, uint8_t ecu_port_map, uint8_t onoff_bitmask)
{
    if (!initialized) return false;

    char buffer[3];
    buffer[0] = dest_addr;
    buffer[1] = ecu_port_map;
    buffer[2] = onoff_bitmask;

    return send_can_frame((canid_t)CAN_ID_TX_CMD::EN_ECU_PORTS, 3, buffer);
}

int8_t MCP2517FD::get_available_can_id()
{
    for (int i = 0; i < _slaves_number; i++)
    {
        if (can_slaves[i].assigned == false)
        {
            return can_slaves[i].id;
        }
    }
    cout << "[CAN Internal] No available/unused CAN ID to assign to a slave controller." << endl;
    return -1;
}

void MCP2517FD::set_can_id_assigned(int8_t id, bool assigned)
{
    for (int i = 0; i < _slaves_number; i++)
    {
        if (can_slaves[i].id == id)
        {
            can_slaves[i].assigned = assigned;
            return;
        }
    }
}

void MCP2517FD::send_heartbeat_broadcast()
{
    if (!initialized) return;

    char buffer[2];
    buffer[0] = BROADCAST_ADDR;
    buffer[1] = 0xff;

    send_can_frame((canid_t)CAN_ID_TX_CMD::HEARTBEAT, 2, buffer);
}

bool MCP2517FD::is_can_socket_in_error_state()
{
    string cmd_output = exec("ip -details -s link show "+CAN_IF);
    string searched_error_str1 = "can <FD> state BUS-OFF";
    string searched_error_str2 = "can <FD> state STOPPED";

    size_t p1 = cmd_output.find(searched_error_str1);
    if (p1 != string::npos)
    {
#ifdef DEBUG_CAN
        cout << "[CAN Internal] BUS-OFF state found for " << CAN_IF << "!" << endl;
#endif // DEBUG_CAN
        return true;
    }

    p1 = cmd_output.find(searched_error_str2);
    if (p1 != string::npos)
    {
#ifdef DEBUG_CAN
        cout << "[CAN Internal] STOPPED state found for " << CAN_IF << "!" << endl;
#endif // DEBUG_CAN
        return true;
    }

    return false;
}

void MCP2517FD::error_recovery_loop()
{
    while (1)
    {
        if (initialized)
        {
            if (is_can_socket_in_error_state())
            {
                restart_interface();
            }
        }
        sleep(10);
    }
}

void MCP2517FD::heartbeat_loop()
{
    while (1)
    {
        if (!initialized)
        {
            cout << "[CAN Internal] Heartbeat broadcast message from master skipped due CAN socket not being initialized!" << endl;
            sleep(1);
        }
        else
        {
            send_heartbeat_broadcast();
            usleep(750000); //0.75s
        }
    }
}

bool MCP2517FD::socket_still_exists()
{
    string iface = exec("ifconfig | grep "+CAN_IF+":");
    if (iface.length() == 0) {
        return false;
    }
    return true;
}

void MCP2517FD::send_frame(uint16_t id, uint8_t msg_size, char *data) {
    cout << "used funcion " << __func__ << endl;
    send_can_frame(id, msg_size, data);
}

bool MCP2517FD::reset_can_driver(int epoll_fd) {
    struct epoll_event ev;
    ev.data.fd = Ican_driver.get_socket_fd();
    ev.events = EPOLLIN | EPOLLERR | EPOLLHUP;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, Ican_driver.get_socket_fd(), &ev) == -1) {
        std::cout << __func__ << " [Internal CAN] Error: failed to add socket to epoll."<<std::endl;
        // close(epoll_fd);
        // return false;
    }
    std::cout << __func__ << " [Internal CAN] reset triggered"<< std::endl;
    Ican_driver.reset();
    
    ev.data.fd = Ican_driver.get_socket_fd();
    ev.events = EPOLLIN | EPOLLERR | EPOLLHUP;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, Ican_driver.get_socket_fd(), &ev) == -1) {
        std::cout << __func__ << " [Internal CAN] Error: failed to add socket to epoll." << std::endl;
        // close(epoll_fd);
        return false;
    }
    return true;
}

void MCP2517FD::mainloop()
{
    int epoll_fd;
    int EPOLL_TIMEOUT = 2000; // epoll timeout in ms
    struct canfd_frame can_frame_fd;
    struct epoll_event ev;
    struct epoll_event events[1];
    
    sleep(10);
    IoExpanderLogic::get_instance().reset_all_slaves();

    // Create Epoll file descriptor
    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        std::cout<<__func__<<"[Internal CAN] Error: epoll_create failed!"<<std::endl;
        return;
    }else{
        std::cout<<__func__<<"[Internal CAN] epoll_create successfully!"<<std::endl;
    }
    
    initialized = true;
       // Get the CAN socket file descriptor
    int can_fd = Ican_driver.get_socket_fd();

     // Configure epoll to watch this CAN socket
     ev.data.fd = can_fd;                         // store fd in event
     ev.events  = EPOLLIN | EPOLLERR | EPOLLHUP;  // data, error, hangup
    
     // Register CAN socket with epoll
     if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, can_fd, &ev) == -1) {
        std::cout << __func__ << "[Internal CAN]"
                  << " Error: failed to add CAN socket to epoll."
                  << std::endl;
        close(epoll_fd);
        return;
    }
    
    sleep(1); 
    
    while (1) {
         // Wait indefinitely until an event occurs on the CAN socket
        int nfds = epoll_wait(epoll_fd, events, 1, EPOLL_TIMEOUT); 
        
        if (nfds == -1) {
            std::cout<< __func__
                     << " [Internal CAN] Error: epoll_waiting!"<<std::endl;
            continue;
        }

        if (nfds == 0) {
            std::cout<< __func__ << " [Internal CAN] reached timeout 2s."<<std::endl;        
            reset_can_driver(epoll_fd);
            continue;
        }

        if (events[0].events & (EPOLLERR | EPOLLHUP)) {
            std::cout << __func__
                      << " [Internal CAN] error or hangup detected!" << std::endl;

            // Try to reset the CAN driver and re-register socket
            if (!reset_can_driver(epoll_fd))
                break;   // exit loop if reset fails

            continue;
        }


         // Data is available to read
         try {
                // Check if CAN-FD mode is enabled
                if (Ican_driver.recive_frame(can_frame_fd)) {
                    // Successfully received → parse frame
                    parse_can_frame(can_frame_fd);
                } else {
                    // Receive failed → reset CAN driver
                    std::cout << __func__
                            << " [Internal CAN] CAN-FD receive failed!" << std::endl;

                    if (!reset_can_driver(epoll_fd))
                        break;
                }
            
        } catch (...) {
            // Catch any unexpected exception during read/parsing
            std::cout << "[Internal CAN] Exception while reading frames!" << std::endl;
        }
        
    }
    
    close(epoll_fd);
}
} // namespace

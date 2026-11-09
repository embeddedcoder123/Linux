#include <iostream>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <cstring>
#include <sstream>
#include <thread>
#include <linux/i2c-dev.h>
#include <sstream>

#include "../../include/json/json.hpp"

#include "exec.h"
#include "MAX7300.h"

using namespace std;
using namespace common;
using json = nlohmann::json;

#define CONFIG_REG 0x04

//Single-bit masks
#define D0 0b00000001
#define D1 0b00000010
#define D2 0b00000100
#define D3 0b00001000
#define D4 0b00010000
#define D5 0b00100000
#define D6 0b01000000
#define D7 0b10000000

//Double-bits masks
#define DO_D1 0b00000011
#define D2_D3 0b00001100
#define D4_D5 0b00110000
#define D6_D7 0b11000000

namespace max7300 {

#define I2C_PAYLOAD_SIZE 2

MAX7300::MAX7300(string path, uint8_t address, tuple<bool,uint8_t,string,bool> *pinmodes):
        i2cPath(path),
        i2cAddress(address)
    {
            this->pinmodes = pinmodes;
            this->i2cFile = -1;
            this->init();
    }

MAX7300::~MAX7300(){
    close(i2cFile);
}


bool MAX7300::send_pulse_to_port(PORT p, int64_t long_msecs)
{
    thread t([=]() {
        set_logical_io_state_to_port(p,true);
        this_thread::sleep_for(chrono::milliseconds(long_msecs));
        set_logical_io_state_to_port(p,false);
    });
    t.detach();
    return true;
}

void MAX7300::init() {
    if(0 < i2cFile) close(i2cFile);
    if ((i2cFile = open(i2cPath.c_str(), O_RDWR)) < 0) {
        cout << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] Failed to open the i2c bus!" << endl;
        i2cFile = -1;
        initialized = false;
        return;
    }
    if (ioctl(i2cFile, I2C_SLAVE, i2cAddress) < 0) {
        cout << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] ioctl error: " << to_string(errno) << endl;
        i2cFile = -1;
        initialized = false;
        return;
    }

    init_all_io();
    cout << hex << i2cAddress << " i2c initialized properly!"  << dec << endl;
    // probe_all_io_states();
    initialized = true;
}

void MAX7300::init_all_io()
{
    write_register(CONFIG_REG,0x01);

    configure_ports(  P4_P7, get<MODE>(pinmodes[4]),  get<MODE>(pinmodes[5]),  get<MODE>(pinmodes[6]),  get<MODE>(pinmodes[7]));
    configure_ports( P8_P11, get<MODE>(pinmodes[8]),  get<MODE>(pinmodes[8]),  get<MODE>(pinmodes[10]), get<MODE>(pinmodes[11]));
    configure_ports(P12_P15, get<MODE>(pinmodes[12]), get<MODE>(pinmodes[13]), get<MODE>(pinmodes[14]), get<MODE>(pinmodes[15]));
    configure_ports(P16_P19, get<MODE>(pinmodes[16]), get<MODE>(pinmodes[17]), get<MODE>(pinmodes[18]), get<MODE>(pinmodes[19]));
    configure_ports(P20_P23, get<MODE>(pinmodes[20]), get<MODE>(pinmodes[21]), get<MODE>(pinmodes[22]), get<MODE>(pinmodes[23]));
    configure_ports(P24_P27, get<MODE>(pinmodes[24]), get<MODE>(pinmodes[25]), get<MODE>(pinmodes[26]), get<MODE>(pinmodes[27]));
    configure_ports(P28_P31, get<MODE>(pinmodes[28]), get<MODE>(pinmodes[29]), get<MODE>(pinmodes[30]), get<MODE>(pinmodes[31]));

    set_initial_io_states();
}

void MAX7300::set_initial_io_states()
{
    // Initial logical states - 0-3 shall never be touched
    for (int i = 4; i < NMB_OF_BOARD_PINS; i++)
    {
        if (get<ENABLED>(pinmodes[i]))
        {
            set_logical_io_state(i, get<INITIAL_STATE>(pinmodes[i]));
        }
    }
}

void MAX7300::configure_ports(uint8_t addr, uint8_t mode1, uint8_t mode2, uint8_t mode3, uint8_t mode4)
{
    uint8_t composite_value = 0;

    composite_value |= ((mode4 & 0x03)<<6);
    composite_value |= ((mode3 & 0x03)<<4);
    composite_value |= ((mode2 & 0x03)<<2);
    composite_value |= (mode1 & 0x03);

    write_register(addr,composite_value);
}

// void MAX7300::probe_all_io_states()
// {
//     uint8_t r1 = 0;
//     uint8_t r2 = 0;
//     uint8_t r3 = 0;
//     uint8_t r4 = 0;

//     r1 = read_register(BULK_PORT_ADDR::P4_11);
//     r2 = read_register(BULK_PORT_ADDR::P12_19);
//     r3 = read_register(BULK_PORT_ADDR::P20_27);
//     r4 = read_register(BULK_PORT_ADDR::P28_31);

//     cached_states[4]  = ((r1&D0) > 0);
//     cached_states[5]  = ((r1&D1) > 0);
//     cached_states[6]  = ((r1&D2) > 0);
//     cached_states[7]  = ((r1&D3) > 0);
//     cached_states[8]  = ((r1&D4) > 0);
//     cached_states[9]  = ((r1&D5) > 0);
//     cached_states[10] = ((r1&D6) > 0);
//     cached_states[11] = ((r1&D7) > 0);
//     //r2
//     cached_states[12] = ((r2&D0) > 0);
//     cached_states[13] = ((r2&D1) > 0);
//     cached_states[14] = ((r2&D2) > 0);
//     cached_states[15] = ((r2&D3) > 0);
//     cached_states[16] = ((r2&D4) > 0);
//     cached_states[17] = ((r2&D5) > 0);
//     cached_states[18] = ((r2&D6) > 0);
//     cached_states[19] = ((r2&D7) > 0);
//     //r3
//     cached_states[20] = ((r3&D0) > 0);
//     cached_states[21] = ((r3&D1) > 0);
//     cached_states[22] = ((r3&D2) > 0);
//     cached_states[23] = ((r3&D3) > 0);
//     cached_states[24] = ((r3&D4) > 0);
//     cached_states[25] = ((r3&D5) > 0);
//     cached_states[26] = ((r3&D6) > 0);
//     cached_states[27] = ((r3&D7) > 0);
//     //r4
//     cached_states[28] = ((r4&D0) > 0);
//     cached_states[29] = ((r4&D1) > 0);
//     cached_states[30] = ((r4&D2) > 0);
//     cached_states[31] = ((r4&D3) > 0);
// }

uint8_t MAX7300::get_port_config_addr(PORT p)
{
    switch (p) {
        case PORT::P7:
        case PORT::P6:
        case PORT::P5:
        case PORT::P4:
            return 0x09;
        case PORT::P11:
        case PORT::P10:
        case PORT::P9:
        case PORT::P8:
            return 0x0A;
        case PORT::P15:
        case PORT::P14:
        case PORT::P13:
        case PORT::P12:
            return 0x0B;
        case PORT::P19:
        case PORT::P18:
        case PORT::P17:
        case PORT::P16:
            return 0x0C;
        case PORT::P23:
        case PORT::P22:
        case PORT::P21:
        case PORT::P20:
            return 0x0D;
        case PORT::P27:
        case PORT::P26:
        case PORT::P25:
        case PORT::P24:
            return 0x0E;
        case PORT::P31:
        case PORT::P30:
        case PORT::P29:
        case PORT::P28:
            return 0x0F;
        default:
            cout << "Error: unmapped logical port passed to get_port_addr()" << endl;
    }
    return 0;
}

uint8_t MAX7300::get_port_addr(PORT p)
{
    /* Single-port r/w addresses (data bit D0. D7–D1 read as 0)*/
    return (uint8_t)p;
}


PORT MAX7300::get_port_addr_from_id(int8_t gpio_id)
{
    if (gpio_id < 4 || gpio_id > 31) {
        cout << "GPIO out of range - IO EXP ranges from P4 to P31" << "(Requested: " << (int)gpio_id << ")" << endl;
        return (PORT)PORT_BASE;
    }

    return (PORT)(PORT_BASE + gpio_id);
}

void MAX7300::reset_settings()
{
    set_initial_io_states();
    // probe_all_io_states();
}

int MAX7300::read_register(uint8_t addr)
{
#ifdef DEBUG_IOEXP
        cout << dec << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] read_register(" << (int)addr << ") = " << res << endl;
#endif
    return (int)readI2cRegister(i2cAddress,addr,1);
}

int MAX7300::readI2cRegister(char deviceAddress, char registerToRead, size_t bytesToRead)
{
    // cout << hex << (int)deviceAddress << dec << " >> MAX7300::readI2cRegister" << endl;
    lock_guard<mutex> lock(com_mutex);

    if (write(i2cFile, &registerToRead, ssize_t(1)) != ssize_t(1))
    {
        cout << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] readI2cRegister(): Error writing file: " << string(strerror(errno)) << endl;
        return -1;
    }

    char readArray[bytesToRead];
    if (read(i2cFile, readArray, ssize_t(bytesToRead)) != ssize_t(bytesToRead)) {
        cout << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] readI2cRegister(): Error reading from file: " << string(strerror(errno)) << endl;
        return -1;
    }

    // Build up our full return value
    int newValue = 0;
    for(unsigned int i = 0; i < bytesToRead; i++) {
        newValue += readArray[i] << (8*i);
    }

    return newValue;
}

bool MAX7300::write_register(uint8_t adr, uint8_t data)
{
    uint8_t payload[I2C_PAYLOAD_SIZE];
    payload[0] = adr;
    payload[1] = data;

    lock_guard<mutex> lock(com_mutex);
    if (write(i2cFile, &payload, I2C_PAYLOAD_SIZE) != I2C_PAYLOAD_SIZE)
    {
        cout << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] write_register(): Error writing file: " << to_string(errno) << endl;
        return false;
    }
    return true;
}

GET_RESULT MAX7300::get_logical_io_state_from_port(PORT p)
{
    uint8_t addr = get_port_addr(p);
    int res = read_register(addr);
    GET_RESULT value = LOW;
    if (res == -1){
        value = ERROR;
    } else if (res & 0x01) {
        value = HIGH;
    }
    return value;
}


bool MAX7300::set_logical_io_state_to_port(PORT p, bool state)
{
    uint8_t addr = get_port_addr(p);
    uint8_t value = state ? 0x01 : 0x00;
    if (write_register(addr, value))
    {
        cout << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] Changed logical state of I/O #" << (int)p
            << " to " << (state ? "true" : "false") << endl;
        return state;
    }
    else
    {
        cout << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] Failed while changing logical state of I/O #"
            << (int)p << endl;
        return !state;
    }
}

// bool MAX7300::get_logical_io_state_cached(int8_t id)
// {
//     if (cached_states.find(id) == cached_states.end())
//     {
//         cout << dec << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] Warning! Cached logical state of I/O #" << (int)id << " inexists. Returning false(LOW)..." << endl;
//         return false;
//     }
//     return cached_states[id];
// }

// GET_RESULT MAX7300::get_logical_io_state_live(int8_t id)
// {
//     return get_logical_io_state_from_port(get_port_addr_from_id(id));
// }

GET_RESULT MAX7300::get_logical_io_state(int8_t id)
{
    return get_logical_io_state_from_port(get_port_addr_from_id(id));
}

bool MAX7300::set_logical_io_state(int8_t id, bool state)
{
    return set_logical_io_state_to_port(get_port_addr_from_id(id), state);
}

bool MAX7300::send_pulse(int8_t id, int64_t long_msecs) {
    cout << dec << "[MAX7300 - 0x" << hex << (int)i2cAddress << dec << "] send_pulse(" << (int)id << "," << long_msecs << ")" << endl;
    return send_pulse_to_port(get_port_addr_from_id(id), long_msecs);
}

} // namespace

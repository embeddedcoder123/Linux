#ifndef MAX7300_H
#define MAX7300_H

#include <string>
#include <thread>
#include <map>
#include <mutex>

#define NMB_OF_BOARD_PINS 32

#define IO_MODE_OUTPUT          1
#define IO_MODE_INPUT_WO_PULLUP 2
#define IO_MODE_INPUT_PULLUP    3
#define IO_MODE_DEFAULT         IO_MODE_OUTPUT

#define ENABLED         0
#define MODE            1
#define IDENTIFIER      2
#define INITIAL_STATE   3

#define IO_HIGH     true
#define IO_LOW      false
#define IO_DEFAULT  IO_LOW

using namespace std;

/**

Port Configuration Map
                                                             Register Data (bits)
REGISTER 			                        ADDRESS(HEX)   	D7 D6 D5 D4 D3 D2 D1 D0

Port Configuration for P7, P6, P5, P4       0x09 			P7    P6    P5    P4
Port Configuration for P11, P10, P9, P8     0x0A 			P11   P10   P9    P8
Port Configuration for P15, P14, P13, P12   0x0B 			P15   P14   P13   P12
Port Configuration for P19, P18, P17, P16   0x0C 			P19   P18   P17   P16
Port Configuration for P23, P22, P21, P20   0x0D 			P23   P22   P21   P20
Port Configuration for P27, P26, P25, P24   0x0E 			P27   P26   P25   P24
Port Configuration for P31, P30, P29, P28   0x0F 			P31   P30   P29   P28


Port Configuration Matrix

Never Use            0b00
Mode Output          0b01
Mode Input wo Pullup 0b10
Mode Input w Pullup  0b11

*/


namespace max7300 {

#define PORT_BASE 0x20

enum PORT {
    P4 = PORT_BASE + 4,
    P5, P6, P7, P8, P9, P10, P11,
    P12, P13, P14, P15, P16, P17,
    P18, P19, P20, P21, P22, P23,
    P24, P25, P26, P27, P28, P29,
    P30, P31
};

enum BULK_PORT_ADDR {
    P4_11 = 0x44,
    P12_19 = 0x4C,
    P20_27 = 0x54,
    P28_31 = 0x5C // only bits D0-D3
};

enum CONF_PORT_ADDR {
    P4_P7 = 0x09,
    P8_P11 = 0x0A,
    P12_P15 = 0x0B,
    P16_P19 = 0x0C,
    P20_P23 = 0x0D,
    P24_P27 = 0x0E,
    P28_P31 = 0x0F
};

enum PORT_CONFIG {
    OUTPUT               = 0b01,
    INPUT_WITHOUT_PULLUP = 0b10,
    INPUT_WITH_PULLUP    = 0b11
};

enum GET_RESULT {
    LOW = 0,
    HIGH = 1,
    ERROR = 2
};

class MAX7300 {

    // IOExp i2c
    int i2cFile = -1;
    const string i2cPath;
    const uint8_t i2cAddress;
    tuple<bool,uint8_t,string,bool> *pinmodes;
    mutex com_mutex;
    bool initialized = false;
    // map<int8_t,bool> cached_states;

    uint8_t get_port_config_addr(PORT p);
    uint8_t get_port_addr(PORT p);
    PORT get_port_addr_from_id(int8_t gpio_id);

    void configure_ports(uint8_t addr, uint8_t mode1, uint8_t mode2, uint8_t mode3, uint8_t mode4);
    void init_all_io();

    GET_RESULT get_logical_io_state_from_port(PORT p);
    bool set_logical_io_state_to_port(PORT p, bool state);
    bool send_pulse_to_port(PORT p, int64_t long_msecs);

    int readI2cRegister(char deviceAddress, char registerToRead, size_t bytesToRead);

    // void i2c_validator_loop();

    // void probe_all_io_states();

    void set_initial_io_states();

public:

    void init();
    MAX7300(string path, uint8_t address, tuple<bool,uint8_t,string,bool> *pinmodes);
    ~MAX7300();
    int read_register(uint8_t adr);
    bool write_register(uint8_t adr, uint8_t data);

    GET_RESULT get_logical_io_state(int8_t id);
    // GET_RESULT get_logical_io_state_live(int8_t id);
    // bool get_logical_io_state_cached(int8_t id);
    bool set_logical_io_state(int8_t id, bool state);
    bool send_pulse(int8_t id, int64_t long_msecs);

    void reset_settings();
};

} // namespace

#endif // MAX7300_H

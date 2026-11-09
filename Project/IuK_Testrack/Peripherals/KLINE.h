#ifndef KLINE_H
#define KLINE_H

#include <thread>
#include <string.h>  /* String function definitions */
#include <sstream>
#include <iostream>
#include <termios.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/signal.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include "ioexpanderlogic.h"
#include "../common/file_driver.h"
#include "../include/json/json.hpp"

#define BAUDRATE9600 B9600
#define PORT "/dev/ttyAMA1"
#define _POSIX_SOURCE 1
using namespace ioexpanderlogic;
using namespace std;
using json = nlohmann::json;

namespace kline {

class KLINE {

    // UART
    int fd;
    char buffer[255];

    bool auto_ecall_on = false;
    bool alive_msg_on = true;
    char *rawBinaryData;
    size_t dataSize;
    const char default_heartbeat[2] = { (char)0x0F, (char)0xF0 };
    string get_default_crash_hexcode();
    // const string default_crash_hexcode = "A35C801528FCD5C455555589011E0AC040B00AC0040A28C085";

    const string default_crash_hexcode_sp21 = "A35C801532FCD5C105880901017F0AC010B00AC0400A28C0B6";
    const string default_crash_hexcode_sp25 = "A35C80153C01555555555545010101180401011850010118F5";

    string crash_signal_path;
    FileDriver crash_signal_file;
    string crash_hexcode;

    size_t hexStringToRawData(const string& hexString, char* rawData);

    struct termios oldtio, newtio;
    struct sigaction saio;

    bool uart_initialized = false;
    bool uart_setup(void);

    void mainloop();
    json default_crash_code_json();
    void persist_crash_code();
    void restore_persisted_crash_code();
    void print_crash_code();
    std::string get_serial_device();
    
    IoExpanderLogic& ioexp_controller_instance;
    volatile bool is_loop_active = false;
    volatile bool is_loop_thread = false;

    KLINE();
    ~KLINE(){ close(fd);}
    KLINE(const KLINE &) = delete;
    KLINE & operator = (const KLINE &) = delete;
public:
    static KLINE& get_instance();
    void start_auto_ecall();
    void start_cycle_with_signal(const string crash_code);
    void stop_auto_ecall();
    void stop_alive_msg();
    void start_alive_msg();
    void start_loop();
    void stop_loop();
};

}

#endif // KLINE_H

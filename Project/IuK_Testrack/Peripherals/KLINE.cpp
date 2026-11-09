#include "KLINE.h"

#include "../include/json/json.hpp"
#include <sstream>
#include "../common/exec.h"

#define CRASH_SIGNAL_FILE_PATH_SP21 "/IuK/sp21/crashsignal.json"
#define CRASH_SIGNAL_FILE_PATH_SP25 "/IuK/sp25/crashsignal.json"

using namespace std;
using json = nlohmann::json;

namespace kline {

template<typename T>
T get_json_value(nlohmann::json object, std::string key, T def) {
    try {
        def = object.value<T>(key, def);
    }catch(std::exception &e){
        std::cout << "Exception: " << e.what() << std::endl;
    }
    return def;
}

void KLINE::mainloop()
{
    cout << "[KLINE] Starting loop" << endl;
    while (is_loop_active)
    {
        if (auto_ecall_on)
        {
            if (alive_msg_on)
            {
                // char rawBinaryData[crash_hexcode.length()/2 + 1];
                // size_t dataSize = hexStringToRawData(crash_hexcode, rawBinaryData);

                // Send the raw binary data
                int n = write(fd, rawBinaryData, dataSize);
                if (n < 0)
                {
                    cout << "[KLINE] Error while writing to UART" << endl;
                    break;
                }
            }
        }
        else
        {
            if (alive_msg_on)
            {
                int n;
                n = write(fd, default_heartbeat, sizeof(default_heartbeat));

                if (n < 0)
                {
                    cout << "[K-LINE] Error while writing to UART" << endl;
                    break;
                }
            }
        }
        usleep(100000);
    }
    is_loop_thread = false;
    cout << "[K-LINE] Stoping loop" << endl;
}

size_t KLINE::hexStringToRawData(const string& hexString, char* rawData) {
    size_t dataSize = 0;

    // Iterate over pairs of hex characters and convert to binary
    for (size_t i = 0; i < hexString.length(); i += 2)
    {
        std::string byteString = hexString.substr(i, 2);
        char byte = static_cast<char>(strtol(byteString.c_str(), nullptr, 16));
        rawData[dataSize++] = byte;
    }

    return dataSize;
}


KLINE::KLINE() : ioexp_controller_instance(IoExpanderLogic::get_instance()) {
    if (ioexp_controller_instance.is_sp25()) {
        crash_signal_path = CRASH_SIGNAL_FILE_PATH_SP25;
    } else {
        crash_signal_path = CRASH_SIGNAL_FILE_PATH_SP21;
    }
    uart_setup();
    crash_signal_file = FileDriver(crash_signal_path, default_crash_code_json());
    crash_hexcode = get_json_value(crash_signal_file.get(), "crashSignal", get_default_crash_hexcode());
    rawBinaryData = new char[crash_hexcode.length()/2 + 1];
    dataSize = hexStringToRawData(crash_hexcode, rawBinaryData);
}

void KLINE::start_loop() {
    if(!is_loop_thread) {
        is_loop_thread = true;
        is_loop_active = true;
        thread t1(&KLINE::mainloop, this);
        t1.detach();
    }
}

void KLINE::stop_loop() {
    is_loop_active = false;
}

KLINE& KLINE::get_instance() {
    static KLINE instance;
    return instance;
}

bool KLINE::uart_setup() {

    std::string dev =  get_serial_device();
    if(dev.empty()) {
        std::cout << "[KLINE] not found UART device" << std::endl;
        return false;
    }

    if (fd > 0) {
        close(fd);
        fd = -1;
    }
    
    dev = "/dev/" + dev;
    std::cout << "[KLINE] Trying to connect to device: " << dev << std::endl;
    fd = open(dev.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        std::cout << "[KLINE] Failed to open UART" << std::endl;
        return false;
    }

    tcgetattr(fd, &oldtio);

    newtio.c_cflag = BAUDRATE9600 | CS8 | CLOCAL | CREAD | PARENB | CSTOPB;
    newtio.c_iflag = IGNPAR;
    newtio.c_oflag = 0;
    newtio.c_lflag = 0;
    tcflush(fd, TCIFLUSH);
    tcsetattr(fd, TCSANOW, &newtio);

    cout << "[KLINE] UART initialized successfully!" << endl;
    uart_initialized = true;
    return true;
}

json KLINE::default_crash_code_json() {
    json elem;
    elem["crashSignal"] = get_default_crash_hexcode();
    return elem;
}

void KLINE::persist_crash_code() {
    cout << "[KLINE] Persisting default crash signal file..." << endl;
    json elem;
    elem["crashSignal"] = crash_hexcode;
    crash_signal_file.save(elem);
}

string KLINE::get_default_crash_hexcode() {
    return ioexp_controller_instance.is_sp25() ? default_crash_hexcode_sp25 : default_crash_hexcode_sp21;
}

void KLINE::restore_persisted_crash_code() {
    cout << "[KLINE] Restoring persisted crash signal..." << endl;
    crash_signal_file.save(default_crash_code_json());
    crash_hexcode = get_default_crash_hexcode();
    delete[] rawBinaryData;
    rawBinaryData = new char[crash_hexcode.length()/2 + 1];
    dataSize = hexStringToRawData(crash_hexcode, rawBinaryData);
}

void KLINE::start_alive_msg() {
    alive_msg_on = true;
    cout << "[KLINE] aliveMsg set to ON!" << endl;
}

void KLINE::stop_alive_msg() {
    alive_msg_on = false;
    cout << "[KLINE] aliveMsg set to OFF!" << endl;
}

void KLINE::start_auto_ecall() {
    restore_persisted_crash_code();
    auto_ecall_on = true;
    print_crash_code();
    cout << "[KLINE] Auto eCall set to ON!" << endl;
    alive_msg_on = true;
}

void KLINE::start_cycle_with_signal(const string crash_code) {
    if (crash_code.empty() || crash_code == "---")
    {
        cout << "[KLINE] Auto eCall set to ON with empty crashSignal, restoring factory default..." << endl;
        crash_hexcode = get_default_crash_hexcode();
        persist_crash_code();
    }
    else
    {
        cout << "[KLINE] Auto eCall set to ON with crashSignal: " << crash_code << endl;
        crash_hexcode = crash_code;
        persist_crash_code();
    }
    delete[] rawBinaryData;
    rawBinaryData = new char[crash_hexcode.length()/2 + 1];
    dataSize = hexStringToRawData(crash_hexcode, rawBinaryData);
    auto_ecall_on = true;
    print_crash_code();
}

void KLINE::stop_auto_ecall() {
    auto_ecall_on = false;
    cout << "[KLINE] Auto eCall set to OFF!" << endl;
}

void KLINE::print_crash_code() {
    stringstream ss;
    ss << hex;
    for(size_t i =0; i < dataSize; ++i) {
        ss << (int)rawBinaryData[i] << " ";
    }
    ss << dec;
    cout << __func__ << " crashcode : " << ss.str() << endl;
}

std::string KLINE::get_serial_device() {
    //return common::exec("ls /dev/ | grep -o \"ttyUSB[0-9]\\b\" | uniq | tr -d \"\\n\"");
    return common::exec("ls /dev/ | grep -o \"ttyAMA[0-9]\\b\" | sort -u | tr -d \"\\n\"");
}
} // namespace

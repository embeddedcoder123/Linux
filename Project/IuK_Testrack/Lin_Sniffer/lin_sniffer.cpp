#include <iostream>
#include <string.h>
#include <fcntl.h> // Contains file controls like O_RDWR
#include <errno.h> // Error integer and strerror() function
#include <termios.h> // Contains POSIX terminal control definitions
#include <unistd.h> // write(), read(), close()

#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/server/TSimpleServer.h>
#include <thrift/transport/TServerSocket.h>
#include <thrift/transport/TBufferTransports.h>
#include <thrift/transport/TSocket.h>

#include "../../common/peripherals_driver.h"

#include "exec.h"
#include "lin_sniffer.h"

#define KL30F_VSENSE_IO 30

//#define DEBUG_LIN

using namespace std;
using namespace common;
using namespace apache::thrift;
using namespace apache::thrift::protocol;
using namespace apache::thrift::transport;

namespace lin_sniffer
{
    Lin_Sniffer::Lin_Sniffer() :
        ref_mainloop(new thread(&Lin_Sniffer::mainloop, this)),
        ref_kl30f_loop(new thread(&Lin_Sniffer::kl30f_thread, this)),
        ref_kl30b_check(new thread(&Lin_Sniffer::kl30b_check_loop, this))
    {
        serial_port = 0;
        clampMode = ClampMode::MANUAL;
        was_kl30b_updated = false;
    }

    void Lin_Sniffer::kl30b_check_loop() {
        while(1)
        {
            if(was_kl30b_updated){
                was_kl30b_updated = false;
            }else{
                handle_brc_ctr_kl_30b(0);
            }
            sleep(2);
        }

    }

    bool Lin_Sniffer::init_serial() {

        serial_port = open(SERIAL_PORT, O_RDWR);

        // Check for errors
        if (serial_port < 0) {
            cout << "Error: "<< errno << " from open(): " << strerror(errno) << endl;
            return false;
        }

        struct termios tty;

        if(tcgetattr(serial_port, &tty) != 0) {
            cout << "Error " << errno  << " from tcgetattr: " << strerror(errno) << endl;
            return false;
        }

        // No parity bit
        tty.c_cflag &= ~PARENB;

        // No stop bit
        tty.c_cflag &= ~CSTOPB;

        // 8 bit size
        tty.c_cflag &= ~CSIZE; // Clear all the size bits
        tty.c_cflag |= CS8; // 8 bits per byte

        // 19200 baud
        cfsetspeed(&tty, B19200);

        // Turn on READ & ignore ctrl lines (CLOCAL = 1)
        tty.c_cflag |= CREAD | CLOCAL;

        // Disabling unnecessary flags.
        tty.c_lflag &= ~ICANON; // Canonical
        tty.c_lflag &= ~ECHO; // Disable echo
        tty.c_lflag &= ~ECHOE; // Disable erasure
        tty.c_lflag &= ~ECHONL; // Disable new-line echo
        tty.c_lflag &= ~ISIG; // Disable interpretation of INTR, QUIT and SUSP
        tty.c_iflag &= ~(IXON | IXOFF | IXANY); // Turn off s/w flow ctrl
        tty.c_iflag &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL); // Disable any special handling of received bytes
        tty.c_oflag &= ~OPOST; // Prevent special interpretation of output bytes (e.g. newline chars)
        tty.c_oflag &= ~ONLCR; // Prevent conversion of newlin

        tty.c_cc[VTIME] = 0;
        tty.c_cc[VMIN] = 1;

        // Save tty settings, also checking for error
        if (tcsetattr(serial_port, TCSANOW, &tty) != 0) {
            printf("Error %i from tcsetattr: %s\n", errno, strerror(errno));
            return false;
        }

        serial_port = open(SERIAL_PORT, O_RDWR);

        // Check for errors
        if (serial_port < 0) {
            cout << "Error: "<< errno << " from open(): " << strerror(errno) << endl;
            return false;
        }

        cout << "Serial initialized successfully!\r\n";
        return true;
    }

    void Lin_Sniffer::print_buffer(uint8_t* buf, uint8_t n)
    {
        cout << "[ ";
        for (int i = 0; i < n; i++) printf("%02X ",buf[i]);
        cout << "]\r\n";
    }

    void Lin_Sniffer::mainloop() {

       uint8_t read_buf[12];

       cout << "Entering mainloop...\r\n";

       while (1)
       {
            while (!init_serial())
            {
                cout << "Couldn't initialize serial port. retrying in 5 seconds..." << endl;
                sleep(5);
                continue;
            }

            uint8_t b;
            uint8_t state = 0;
            uint8_t i = 0;
            //uint8_t last = 0xff;

            while (1)
            {
                if(read(serial_port, &b, 1) > 0) {
                    switch (state) {
                        case 0:
                            if (b == 0x00) {
                                state = 1;
                                read_buf[i++] = 0x00;
                            } else {
#ifdef DEBUG_LIN
                                cout << hex << "Dropped: " << (int)b << "\r\n";
#endif
                            }
                        break;
                        case 1:
                            if (b == 0x55) {
                                state = 2;
                                read_buf[i++] = 0x55;
                            } else if (b != 0x00) {
                                i = 0;
                                state = 0;
#ifdef DEBUG_LIN
                                cout << hex << "Dropped: " << (int)b << "\r\n";
#endif
                            }
                        break;
                        case 2:
                            if((b & 0x3F) == 0x07) {
                                state = 3;
                                read_buf[i++] = b;
                            } else if (b == 0x00) {
                                state = 1;
                                i = 1;
                            } else {
                                i = 0;
                                state = 0;
                            }
                        break;
                        case 3:
                            if (i < 12) {
                                    read_buf[i++] = b;
                            } else {
                                parse_message(read_buf,i);
                                state = 0;
                                i = 0;
                            }
                        break;
                    }
               } else {
                   close(serial_port);
                   Lin_Sniffer::init_serial();
               }

            }
        }
    }

    void Lin_Sniffer::kl30f_thread()
    {
        // K30F logic - should reflect the IO state of KL30F VSENSE IO pin
        while (1)
        {
            try {
                PeriheralsDriver driver;
                clampMode = driver.get().get_clamp_mode();
                if (clampMode == ClampMode::BCP)
                {
                    bool state = driver.get().get_io_state(0, KL30F_VSENSE_IO);
                    if (state != driver.get().get_clamps_30f())
                    {
                        driver.get().set_clamp30f(state);
                        cout << "Clamp 30f changes state to: " << state << endl;
                    }
                    clamp30b_state = driver.get().get_clamps_30b();
                }
            } catch (TException& tx) {
                cout << "Error while operating clamp 30f. (" << tx.what() << ")\r\n";
            }
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }

    void Lin_Sniffer::set_clamp_30b(bool state)
    {
        if (clamp30b_state == state) return;
        clamp30b_state = state;
        try {
            PeriheralsDriver driver;
            driver.get().set_clamp30b(state);
            cout << "Clamp 30b changes state to: " << state << endl;
        } catch (TException& tx) {
            cout << "Error while operating clamp 30b. (" << tx.what() << ")\r\n";
        }
    }

    void Lin_Sniffer::handle_brc_ctr_kl_30b(uint8_t b)
    {
        if (clampMode == ClampMode::MANUAL) return;

        switch ((b&0x0C)>>2) {

            case 0:
                set_clamp_30b(false);
            break;

            case 1:
                set_clamp_30b(true);
            break;

            case 2:
            case 3:
                cout << "BRC_CTR_KL_30B indicates failure\r\n";
            break;
        }
    }

    void Lin_Sniffer::parse_message(uint8_t *data, uint8_t buffer_size)
    {
        // Startword(2 bytes) / PID(1 byte) / Payload (1...n bytes) / Checksum (1 byte)
        // [00 55] [47] [00 ff 04 f0 ff ff ff ff] c3 - Example of valid message
        was_kl30b_updated = true;
        if (buffer_size != 12) {
#ifdef DEBUG_LIN
            cout << "Frames with other than 12 bytes in size are not handled. (" << (int)buffer_size << " bytes). Parsing skipped.\r\n" << endl;
#endif
            return;
        }

        if (data[0] != 0x00 || data[1] != 0x55) {
#ifdef DEBUG_LIN
            cout << "Expected startword 0055h. Parsing skipped.\r\n" << endl;
#endif
            return;
        }

        switch (data[2]&0x3F) // PID is only 6 bits
        {
            case 0x06:
#ifdef DEBUG_LIN
                cout << "[STATUS JBR] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            break;

            case 0x07:
#ifdef DEBUG_LIN
                cout << "[BROADCAST STEUERUNG KLEMMEN] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            handle_brc_ctr_kl_30b(data[5]); // 3rd byte of the payload
            break;

            case 0x08:
#ifdef DEBUG_LIN
                cout << "[KONFIGURATION JBR] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            break;

            case 0x09:
#ifdef DEBUG_LIN
                cout << "[FEHLER STATUS JBR] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            break;

            case 0x0A:
#ifdef DEBUG_LIN
                cout << "[FEHLER STATUS JBF] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            break;

            case 0x0B:
#ifdef DEBUG_LIN
                cout << "[STATUS SAFE CLAMP SUPPLY] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            break;

            case 0x0C:
#ifdef DEBUG_LIN
                cout << "[BROADCAST SAFE CLAMP SUPPLY] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            break;

            case 0x3D:
#ifdef DEBUG_LIN
                cout << "[SLAVE RESP] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            break;

            case 0x3C:
#ifdef DEBUG_LIN
                cout << "[MASTER REQ] ";
                print_buffer(&data[3], buffer_size-3);
#endif
            break;

            default:
#ifdef DEBUG_LIN
                cout << hex << "Unmapped frame received! ID: " << (int)data[2] << "\r\n";
#endif
            break;
        }
    }
}

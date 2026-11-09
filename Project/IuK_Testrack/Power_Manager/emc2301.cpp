// Written for the EMC2301 fan.

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <sstream>

#include <iostream>
#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/server/TSimpleServer.h>
#include <thrift/transport/TServerSocket.h>
#include <thrift/transport/TBufferTransports.h>
#include <thrift/transport/TSocket.h>

#include "emc2301.h"
#include "exec.h"

#define FAN_CONTROLLER_ADDRESS   0x2f
#define I2C_PATH                 "/dev/i2c-11"
#define I2C_BUS                  11

#define PRODUCT_ID_REG           0xFD
#define MANUFACTURER_ID_REG      0xFE

#define FAN_SPEED_REG            0x30

#define EMC2301_PPRODUCT_ID      0x37
#define MICROCHIP_MANUFACTURER   0x5D


#define FAN_OFF    0x00
#define FAN_30     0x4B
#define FAN_50     0x7F
#define FAN_100    0xFF


using namespace std;
using namespace common;
using namespace emc2301;

using namespace apache::thrift;
using namespace apache::thrift::protocol;
using namespace apache::thrift::transport;

//#define DEBUG_FAN

EMC2301::EMC2301() : ref_mainloop(new thread(&EMC2301::mainloop, this)) {
    i2cFile = -1;
    currently_set_speed = 1;
    if (initialized()) {
        cout << "Fan controller (EMC2301) initialized correctly!" << endl;
    }
}

uint8_t EMC2301::read_register(uint8_t addr)
{
    int res = readI2cRegister(FAN_CONTROLLER_ADDRESS,addr,1);
#ifdef DEBUG_FAN
    cout << dec << "EMC2301::read_register(" << (int)addr << ") = " << res << endl;
#endif
    return res;
}


bool EMC2301::validate_fan()
{
    if ((read_register(MANUFACTURER_ID_REG) == MICROCHIP_MANUFACTURER)
       && (read_register(PRODUCT_ID_REG) == EMC2301_PPRODUCT_ID))
    {
        cout << "Fan controller validated correctly." << endl;
        fan_validated = true;
        return true;
    } else {
        cout << "Incorrect manufacturer/product probed on " << I2C_PATH << "!" << endl;
        fan_validated = false;
        return false;
    }
}

void EMC2301::set_fan_speed(uint8_t speed)
{
    // extra retry
    if (!fan_validated)
    {
        validate_fan();
    }

    if (fan_validated)
    {
        // work around for quick impl.
        if (currently_set_speed != speed)
        {
            cout << exec("i2cset -y "+to_string(I2C_BUS)+" "+to_string(FAN_CONTROLLER_ADDRESS)+" "+to_string(FAN_SPEED_REG)+" "+to_string(speed));
            currently_set_speed = speed;
        }
    }
    else
    {
        cout << "Fan not validated, ignoring set voltage command." << endl;
    }
}

bool EMC2301::get_bench_temp(float & temp)
{
    // Measure internal temperature
    string cmd = "vcgencmd measure_temp";
    string res = exec(cmd);
    // Example output: temp=35.0'C
    if (res.find("temp=") != string::npos)
    {
#ifdef DEBUG_FAN
        cout << "[EMC2301] Probed " << res << endl;
#endif
        size_t p0 = res.find_first_of("0123456789");
        size_t p1 = res.find("'C");

        try
        {
            string result = res.substr(p0, p1);

            temp = atof(result.c_str());

            if (temp != 0.0f)
                return true;
            else
                return false;
        }
        catch (...)
        {
            temp = 0.0f;
            return false;
        }
    }
    else
    {
        return false;
    }

}

void EMC2301::mainloop()
{
    while (1)
    {
        if (!fan_validated) {
#ifdef DEBUG_FAN
            cout << "Fan controller not validated, ignoring temperature measurements..." << endl;
#endif
            fan_validated = validate_fan();
        } else {

            float probed_temperture = 0.0f;

            if (get_bench_temp(probed_temperture))
            {
                if (probed_temperture < 15.0f)
                {
                    set_fan_speed(FAN_OFF);
                }
                else if (probed_temperture < 25.0f)
                {
                    set_fan_speed(FAN_30);
                }
                else if (probed_temperture < 50.0f)
                {
                    set_fan_speed(FAN_50);
                }
                else
                {
                    set_fan_speed(FAN_100);
                }
            }
            else
            {
                set_fan_speed(FAN_50);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10000));
    }
}


bool EMC2301::initialized() {
    if (i2cFile < 0) {
        if ((i2cFile = open(I2C_PATH, O_RDWR)) < 0) {
            cout << "Failed to open the i2c bus!" << endl;
            fan_validated = false;
            return false;
        }
    }
    fan_validated = validate_fan();
    return true;
}

int EMC2301::readI2cRegister(char deviceAddress, char registerToRead, size_t bytesToRead)
{
    if (ioctl(i2cFile, I2C_SLAVE, deviceAddress) < 0) {
        cout << "ioctl error: " << string(strerror(errno)) << endl;
        return -1;
    }
    if (write(i2cFile, &registerToRead, 1) != 1)
    {
        cout << "Error writing file: " << string(strerror(errno)) << endl;
        return -1;
    }

    // We shouldn't have any reads greater than 2 bytes long, setting to 5 for some overhead right now
    char readArray[5];
    if (read(i2cFile, readArray, bytesToRead) != ssize_t(bytesToRead)) {
        cout << "Error reading from file: " << string(strerror(errno)) << endl;
        return -1;
    }

    // Build up our full return value
    int newValue = 0;
    for(unsigned int i = 0; i < bytesToRead; i++) {
        newValue += readArray[i] << (8*i);
    }

    return newValue;
}

bool EMC2301::readI2cRegister(char deviceAddress, char registerToRead, char* readArray, size_t bytesToRead)
{
    if (ioctl(i2cFile, I2C_SLAVE, deviceAddress) < 0) {
        cout << "ioctl error: " << string(strerror(errno)) << endl;
        return false;
    }
    if (write(i2cFile, &registerToRead, 1) != 1)
    {
        cout << "Error writing file: " << string(strerror(errno)) << endl;
        return false;
    }

    if (read(i2cFile, readArray, bytesToRead) != ssize_t(bytesToRead)) {
        cout << "Error reading from file: " << string(strerror(errno)) << endl;
        return false;
    }

    return true;
}

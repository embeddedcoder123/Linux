// Written for the COTEK AE-800 series.
// Communication protocol User's Manual
// https://docs.rs-online.com/2d34/0900766b8138e282.pdf

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <sstream>
#include <cstring>
#include <iostream>

#include "power_manager.h"
#include "exec.h"

#define VENDOR_NAME_REG 0x00  // 16 bytes
#define CONTROL_REGISTER 0x7C

#define PSU_ADDRESS   0x50
#define I2C_PATH      "/dev/i2c-11"
#define I2C_BUS       11

#define VREG_MSB 0x71
#define VREG_LSB 0x70

#define IREG_MSB 0x73
#define IREG_LSB 0x72


using namespace power_manager;
using namespace std;
using namespace common;

PowerManager::PowerManager() {
    i2cFile = -1;
    if (initialized()) {
        cout << "PSU initialized correctly!" << endl;
    }
}

bool PowerManager::validate_psu()
{
    if (psu_validated)
        return true;

    // read 5 bytes - 0x00 - 0x04
    // should match "COTEK"
    char buffer[6];
    if (readI2cRegister(PSU_ADDRESS, VENDOR_NAME_REG, buffer, 5)) {
        if (strncmp(buffer,"COTEK", 5) == 0) {
            cout << "PSU validated correctly." << endl;
            psu_validated = true;
            uint16_t current = 1500;
            cout << exec("i2cset -y "+to_string(I2C_BUS)+" "+to_string(PSU_ADDRESS)+" "+to_string(IREG_MSB)+" "+to_string((current&0xff00)>>8));
            cout << exec("i2cset -y "+to_string(I2C_BUS)+" "+to_string(PSU_ADDRESS)+" "+to_string(IREG_LSB)+" "+to_string(current&0x00ff));
            return true;
        } else {
            buffer[5] = '\0';
            cout << "Incorrect vendor probed on " << I2C_PATH << ". Expected 'COTEK', but read " <<  buffer << endl;
            psu_validated = false;
            return false;
        }
    } else {
        cout << "Validation of PSU failed. Couldn't read from " << I2C_PATH << endl;
        psu_validated = false;
        return false;
    }
}

bool PowerManager::initialized() {
    if (i2cFile < 0) {
        if ((i2cFile = open(I2C_PATH, O_RDWR)) < 0) {
            cout << "Failed to open the i2c bus!" << endl;
            psu_validated = false;
            return false;
        }
    }
    int8_t attempts = 3;
    while (1)
    {
        if (attempts > 0)
        {
            attempts--;
        }
        else
        {
            return false;
        }

        if (validate_psu())
        {
            // set initial voltage to 13.8V
            set_voltage(1380); // 13.8V * 100
            return true;
        }
        sleep(1);
    }
    return true;
}

int PowerManager::readI2cRegister(char deviceAddress, char registerToRead, size_t bytesToRead)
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

bool PowerManager::readI2cRegister(char deviceAddress, char registerToRead, char* readArray, size_t bytesToRead)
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

void PowerManager::set_voltage(uint16_t voltage) {
    // extra retry
    if (!psu_validated) {
        validate_psu();
    }

    if (psu_validated) {
        // work around for quick impl.
        cout << exec("i2cset -y "+to_string(I2C_BUS)+" "+to_string(PSU_ADDRESS)+" "+to_string(VREG_MSB)+" "+to_string((voltage&0xff00)>>8));
        cout << exec("i2cset -y "+to_string(I2C_BUS)+" "+to_string(PSU_ADDRESS)+" "+to_string(VREG_LSB)+" "+to_string(voltage&0x00ff));

        // Trigger voltage change
        if (voltage > 0) {
            cout << exec("i2cset -y "+to_string(I2C_BUS)+" "+to_string(PSU_ADDRESS)+" "+to_string(CONTROL_REGISTER)+" 0x85") << endl;
        } else {
            cout << exec("i2cset -y "+to_string(I2C_BUS)+" "+to_string(PSU_ADDRESS)+" "+to_string(CONTROL_REGISTER)+" 0x84") << endl;
        }
    } else {
        cout << "PSU not validated, ignoring set voltage command." << endl;
    }
}

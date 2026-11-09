// Written for the MCP45HVX1.

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <sstream>
#include <memory>
#include <string>
#include <iostream>
#include <unistd.h>
#include "MCP45HVX1.h"
#include "exec.h"

#define I2C_PATH                    "/dev/i2c-11"
#define I2C_BUS                     11

#define REG_WIPER_WRITE_COMMAND     0x00 // MCP45HVX1 documentation chapter 7.0 DEVICE COMMANDS
#define REG_WIPER_READ_COMMAND      0x0c // MCP45HVX1 documentation chapter 7.0 DEVICE COMMANDS
#define REG_TCON_READ_COMMAND       0x4c // MCP45HVX1 documentation chapter 7.0 DEVICE COMMANDS
#define REG_TCON_PROPER_VALUE       0xFF // MCP45HVX1 documentation chapter 4.4.1.2 Terminal Control

#define UEXT_CHANGE_THRESHOLD       600 //6V
// #define UEXT_CALC_R1                510
// #define UEXT_CALC_R2                10000
// #define UEXT_THRESHOLD              0.1125
#define UEXT_STEPVALUE              392.156863
#define UEXT_HEXSET_M		    -11.
#define UEXT_HEXSET_B               287

/*
  Calculation
  255 - roundup(((Uin / UEXT_THRESHOLD) *  UEXT_CALC_R1 - (UEXT_CALC_R1 + UEXT_CALC_R2)) / UEXT_STEPVALUE)
  After calculation optimalization and including fakt that Uin value, passed by power supply, is multiplexed by 100
  round(255 - (Uin * factorA / factorB - (UEXT_CALC_R1 + UEXT_CALC_R2)) / UEXT_STEPVALUE)

    factor = 100 / UEXT_THRESHOLD * UEXT_CALC_R1 == factorA / factorB
    In this case
    factor = 408 / 9
    factorA = 408
    factorB = 9

*/
//#define UEXT_R_SUM                  10510 // sum of UEXT_CALC_R1 and UEXT_CALC_R2
//#define UEXT_FACTOR_A               408
//#define UEXT_FACTOR_B               9
//#define UEXT_MAX_BYTE_VALUE         255.0


using namespace std;
using namespace common;
using namespace mcp45hvx1;

#define DEBUG_POT


bool MCP45HVX1::check_tcon(POT_DEVICE dev) {
    return REG_TCON_PROPER_VALUE == read_register(dev, REG_TCON_READ_COMMAND);
}

uint8_t MCP45HVX1::read_register(POT_DEVICE dev, uint8_t addr) {
    int i2cFile;
    ssize_t bufferSize = 2; //data are stored on 10bits, for this reason it is necessary to read 2 bytes
    uint8_t readBuffer[bufferSize];
    if ((i2cFile = open(I2C_PATH, O_RDWR)) < 0) {
        cout << "Failed to open the i2c bus!" << endl;
        return 0;
    }

    if (ioctl(i2cFile, I2C_SLAVE, dev) < 0) {
        cout << "ioctl error: " << to_string(errno) << endl;
        return 0;
    }
    if (write(i2cFile, &addr, 1) != 1)
    {
        cout << "Error writing file: " << to_string(errno) << endl;
        return 0;
    }

    if (read(i2cFile, readBuffer, bufferSize) != bufferSize) {
        cout << "Error reading from file: " << to_string(errno) << endl;
        return 0;
    }
    close(i2cFile);
    cout << "read reg: " << to_string(addr) << " device: " << to_string(dev) << " - " << to_string(readBuffer[0]) << " - " << to_string(readBuffer[1]) << " = " << to_string(*(readBuffer+1)) << endl;
    return *(readBuffer+1);
}

bool MCP45HVX1::write_wiper_register(POT_DEVICE dev, uint8_t value) {
    int i2cFile;
    ssize_t payload_size = 2; //first byte for command and second for value
    uint8_t payload[payload_size];
    payload[0] = REG_WIPER_WRITE_COMMAND;
    payload[1] = value;
    if ((i2cFile = open(I2C_PATH, O_RDWR)) < 0) {
        cout << "Failed to open the i2c bus!" << endl;
        return false;
    }

    if (ioctl(i2cFile, I2C_SLAVE, dev) < 0) {
        cout << "ioctl error: " << to_string(errno) << endl;
        return false;
    }
    if (write(i2cFile, &payload, payload_size) != payload_size)
    {
        cout << "Error writing file: " << to_string(errno) << endl;
        return false;
    }
    close(i2cFile);
    return true;
}

MCP45HVX1::MCP45HVX1(uint16_t uvar) : UVAR_value(uvar){
    var_active = check_tcon(POT_DEVICE::UVAR_POT);
    if(!var_active) {
        cout << "Incorrect TCON register value for Uvar pot. : " << endl;
    }
    ext_active = check_tcon(POT_DEVICE::UEXT_POT);
    if(!ext_active) {
        cout << "Incorrect TCON register value for Uvar pot. : " << endl;
    }
}

void MCP45HVX1::actuate_uvar(uint16_t measured_voltage) {
  //  uint8_t cur_pot_value = read_register(POT_DEVICE::UVAR_POT, REG_WIPER_READ_COMMAND);
  //  if(measured_voltage <  UVAR_value){
  //      write_wiper_register(POT_DEVICE::UVAR_POT, cur_pot_value + 1);
  //  } else if (measured_voltage >  UVAR_value) {
  //      write_wiper_register(POT_DEVICE::UVAR_POT, cur_pot_value - 1);
  //  }
}

void MCP45HVX1::actuate_uext(uint16_t measured_voltage) 
{
    uint8_t ui8_hexval;
    if(UEXT_CHANGE_THRESHOLD < measured_voltage) 
    {
         ui8_hexval = (int)(UEXT_HEXSET_M * (double)measured_voltage/100.0 + UEXT_HEXSET_B);
    }
    else
    {
        ui8_hexval = 0;
    }

    write_wiper_register(POT_DEVICE::UEXT_POT,ui8_hexval);
}

void MCP45HVX1::set_exp_Uvar(uint16_t new_value){
    UVAR_value = new_value;
}

bool MCP45HVX1::is_var_pot_active() {
    return var_active;
}

bool MCP45HVX1::is_ext_pot_active() {
    return ext_active;
}

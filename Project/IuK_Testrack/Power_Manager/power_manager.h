#ifndef PM_H
#define PM_H

#include <memory>
#include <string>

#include "gen-cpp/power_manager_types.h"
using namespace std;

namespace power_manager
{
    class PowerManager
    {
        const string LOG_TAG = "POWER_MANAGER";
        int i2cFile;
        bool psu_validated = false;
        int readI2cRegister(char deviceAddress, char registerToRead, size_t bytesToRead);
        bool readI2cRegister(char deviceAddress, char registerToRead, char* readArray, size_t bytesToRead);

        bool initialized();

    public:
        PowerManager();
        void set_voltage(uint16_t voltage);
        bool validate_psu();
    };
}

#endif // PM_H

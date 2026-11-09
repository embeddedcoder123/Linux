#ifndef EMC2301_H
#define EMC2301_H

#include <memory>
#include <string>
#include <thread>

#include "gen-cpp/power_manager_types.h"
using namespace std;

namespace emc2301
{
    class EMC2301
    {
        int i2cFile;
        bool fan_validated = false;
        int readI2cRegister(char deviceAddress, char registerToRead, size_t bytesToRead);
        bool readI2cRegister(char deviceAddress, char registerToRead, char* readArray, size_t bytesToRead);

        shared_ptr<thread> ref_mainloop;

        bool initialized();
        uint8_t read_register(uint8_t addr);
        void mainloop();
        void set_fan_speed(uint8_t speed);

        bool validate_fan();

        uint8_t currently_set_speed;

    public:
        EMC2301();
        bool get_bench_temp(float & temp);
    };
}

#endif // EMC2301_H

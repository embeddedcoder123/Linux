#ifndef MCP48FVB21_H
#define MCP48FVB21_H

#define SPI_DEVICE_DAC "/dev/spidev1.0"

#include <linux/spi/spidev.h>
#include <memory>
using namespace std;

namespace mcp48fvb21 {

#define MIN_TEMP -40
#define MAX_TEMP 50

const uint16_t ui16_TempSim_DAC_LookupTable[] =
{
    3862, // -40c
    3853,
    3843,
    3831,
    3817,
    3802, // -35c
    3785,
    3767,
    3747,
    3725,
    3702, // -30c
    3678,
    3652,
    3625,
    3597,
    3567, // -25c
    3536,
    3504,
    3471,
    3437,
    3402, // -20c
    3365,
    3328,
    3289,
    3250,
    3210, // -15c
    3169,
    3127,
    3084,
    3041,
    2997, // -10c
    2952,
    2907,
    2861,
    2815,
    2768, // -5c
    2720,
    2672,
    2624,
    2576,
    2527, // 0c
    2477,
    2428,
    2378,
    2328,
    2279, // 5c
    2228,
    2178,
    2128,
    2078,
    2028, // 10c
    1978,
    1928,
    1879,
    1829,
    1780, // 15c
    1731,
    1683,
    1635,
    1587,
    1539, // 20c
    1492,
    1446,
    1400,
    1355,
    1310, // 25c
    1266,
    1223,
    1181,
    1139,
    1098, // 30c
    1058,
    1019,
    981,
    943,
    907,  // 35c
    872,
    838,
    805,
    773,
    742,  // 40c
    713,
    685,
    658,
    632,
    608,  // 45c
    585,
    564,
    544,
    526,
    509 // 50c
};


class MCP48FVB21 {

    const char *spidev = SPI_DEVICE_DAC;

    // DAC spi
    int spi_cs_fd = -1;
    unsigned int spi_speed = 500000; // 0.5mhz
    unsigned char spi_mode = SPI_MODE_0;
    const unsigned char spi_bitsPerWord = 8;

    bool spi_initialized = false;

    void spi_setup();
    void init_dac();
    int SpiWriteAndRead(unsigned char *TxData, unsigned char *RxData, int length);
    uint16_t get_vref_from_temp_input(int16_t temperature);

    MCP48FVB21();
    ~MCP48FVB21() = default;
    MCP48FVB21(const MCP48FVB21 &) = delete;
    MCP48FVB21 & operator = (const MCP48FVB21 &) = delete;

public:
    static MCP48FVB21& get_instance();

    uint16_t read_register(uint8_t adr);
    bool write_register(uint8_t adr, uint16_t data);
    bool write_temperature_register(int32_t temperature);
    // To be removed at some point
    void test();
};

} // namespace

#endif // MCP48FVB21_H

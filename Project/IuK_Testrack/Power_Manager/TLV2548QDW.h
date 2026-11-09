#ifndef TLV2548QDW_H
#define TLV2548QDW_H

#define SPI_DEVICE_ADC "/dev/spidev1.1"

using namespace std;

#define SPI_MODE_0		(0|0)

namespace tlv2548qdw {

//SDI D(15−12) BINARY TLV2548 COMMAND
enum class Command {
    SELECT_ANALOG_INPUT_CHANNEL_0 = 0,
    SELECT_ANALOG_INPUT_CHANNEL_1,
    SELECT_ANALOG_INPUT_CHANNEL_2,
    SELECT_ANALOG_INPUT_CHANNEL_3,
    SELECT_ANALOG_INPUT_CHANNEL_4,
    SELECT_ANALOG_INPUT_CHANNEL_5,
    SELECT_ANALOG_INPUT_CHANNEL_6,
    SELECT_ANALOG_INPUT_CHANNEL_7,
    SW_POWER_DOWN, // (analog + reference)
    READ_CFR_REG_DATA, // shown as SDO D(11−0)
    WRITE_CFR_DATA, //followed by 12-bit data, e.g., 0A100h means external reference
    SELECT_TEST_VOLTAGE_AVG_REFP_REFM,
    SELECT_TEST_VOLTAGE_REFM,
    SELECT_TEST_VOLTAGE_REFP,
    FIFO_READ // FIFO contents shown as SDO D(15−4), D(3−0) = 0000
};

enum class InputChannel {
     ANALOG_INPUT_CHANNEL_0 = 0,
     ANALOG_INPUT_CHANNEL_1,
     ANALOG_INPUT_CHANNEL_2,
     ANALOG_INPUT_CHANNEL_3,
     ANALOG_INPUT_CHANNEL_4,
     ANALOG_INPUT_CHANNEL_5,
     ANALOG_INPUT_CHANNEL_6,
     ANALOG_INPUT_CHANNEL_7
};

class TLV2548QDW {

    const char *spidev = SPI_DEVICE_ADC;

    // ADC spi
    int spi_cs_fd = -1;
    unsigned int spi_speed = 500000; // 0.5 Mhz
    unsigned char spi_mode = SPI_MODE_0;
    const unsigned char spi_bitsPerWord = 8;

    bool spi_initialized = false;

    bool select_channel(InputChannel analog_channel);
    bool spi_setup(void);
    int SpiWriteAndRead(unsigned char *TxData, unsigned char *RxData, int length);

    TLV2548QDW();
    ~TLV2548QDW() = default;
    TLV2548QDW(const TLV2548QDW &) = delete;
    TLV2548QDW & operator = (const TLV2548QDW &) = delete;

public:
    static TLV2548QDW& get_instance();
    uint16_t read_input_channel(InputChannel analog_channel);
    bool init();
};

}

#endif // TLV2548QDW_H

#include <thread>
#include <string.h>  /* String function definitions */
#include <iostream>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#include <unistd.h>
#include <cstring>

#include "TLV2548QDW.h"

//#define DEBUG_ADC

using namespace std;

namespace tlv2548qdw {

TLV2548QDW::TLV2548QDW() {
    if(spi_setup()) {
        init();
    }
}

TLV2548QDW& TLV2548QDW::get_instance()
{
    static TLV2548QDW instance;
    return instance;
}

bool TLV2548QDW::select_channel(InputChannel analog_channel)
{
    int result;
    unsigned char buffer[4];

    memset(buffer, 0, 4);
    buffer[0] = ((uint8_t)analog_channel) << 4;
    buffer[0] |= 0x0F;
    buffer[1] = 0xFF;
    buffer[2] = 0x00;
    buffer[3] = 0x00;
    result = SpiWriteAndRead(buffer, buffer, 4);
    if (result < 0) {
        cout << "SPI read/write failed!" << endl;
        return false;
    }
    return true;
}

#define U_fact_1 0.004262*100  // U_Mess; U_Fix
#define U_fact_2 0.005796*100   // U_Var; U_Ext
#define I_fact 0.0040757*100

#define SW_RC_new 0.8
#define SW_RC_old 0.2
uint16_t ADC_RC_filter_temp_values[8];

uint16_t TLV2548QDW::read_input_channel(InputChannel analog_channel)
{
    if (!select_channel(analog_channel)) {
        cout << "Couldn't select analog input channel " << (int)analog_channel << endl;
        return 0;
    }
    unsigned char tx_buffer[4];
    unsigned char rx_buffer[4];

    // read data
    memset(tx_buffer, 0, 4);
    memset(rx_buffer, 0, 4);
    tx_buffer[0] = ((uint8_t)analog_channel) << 4;
    tx_buffer[0] |= 0x0F;
    tx_buffer[1] = 0xFF;
    tx_buffer[2] = 0x00;
    tx_buffer[3] = 0x00;

    if (SpiWriteAndRead(tx_buffer, rx_buffer, 4) < 0) {
        cout << "SPI read/write failed!" << endl;
        return 0;
    }

    uint16_t res = 0;
    res |= rx_buffer[0];
    res <<= 8;
    res |= rx_buffer[1];
    res >>= 4;

    double output = res;
    switch (analog_channel)
    {
        case InputChannel::ANALOG_INPUT_CHANNEL_0:
        case InputChannel::ANALOG_INPUT_CHANNEL_4:
            output *= U_fact_1;
        break;
        case InputChannel::ANALOG_INPUT_CHANNEL_6:
        case InputChannel::ANALOG_INPUT_CHANNEL_7:
            output *= U_fact_2;
        break;
        case InputChannel::ANALOG_INPUT_CHANNEL_1:
        case InputChannel::ANALOG_INPUT_CHANNEL_2:
        case InputChannel::ANALOG_INPUT_CHANNEL_3:
        case InputChannel::ANALOG_INPUT_CHANNEL_5:
            output *= I_fact;
        break;
    }

    res = output;
#ifdef DEBUG_ADC
    cout << "Output value of analog input channel # " << (int)analog_channel << " : " << res << endl;
#endif
    return res;
}


int TLV2548QDW::SpiWriteAndRead(unsigned char *TxData, unsigned char *RxData, int length)
{
	struct spi_ioc_transfer spi;
	memset(&spi, 0, sizeof spi);
	int retVal = -1;

	spi.tx_buf = (unsigned long)TxData;		//transmit from "data"
	spi.rx_buf = (unsigned long)RxData;		//receive into "data"
	spi.len = length;
	spi.delay_usecs = 0;
	spi.speed_hz = spi_speed;
	spi.bits_per_word = spi_bitsPerWord;
	spi.cs_change = 0; //0=Set CS high after a transfer, 1=leave CS set low

	retVal = ioctl(spi_cs_fd, SPI_IOC_MESSAGE(1), &spi);

	if(retVal < 0)
	{
	    cout << "Error - Problem transmitting spi data..ioctl - retVal: " << retVal << endl;
	}

	return retVal;
}

bool TLV2548QDW::spi_setup() {
    int status_value = -1;

    spi_cs_fd = open(spidev, O_RDWR);
    if (spi_cs_fd < 0) { cout << "Error - Could not open SPI device" << endl; return false; }

    status_value = ioctl(spi_cs_fd, SPI_IOC_WR_MODE, &spi_mode);
    if(status_value < 0) { cout << "Could not set SPIMode (WR)...ioctl fail" << endl; return false; }

    status_value = ioctl(spi_cs_fd, SPI_IOC_RD_MODE, &spi_mode);
    if(status_value < 0) { cout << "Could not set SPIMode (RD)...ioctl fail" << endl; return false; }

    status_value = ioctl(spi_cs_fd, SPI_IOC_WR_BITS_PER_WORD, &spi_bitsPerWord);
    if(status_value < 0) { cout << "Could not set SPI bitsPerWord (WR)...ioctl fail" << endl; return false; }

    status_value = ioctl(spi_cs_fd, SPI_IOC_RD_BITS_PER_WORD, &spi_bitsPerWord);
    if(status_value < 0) { cout << "Could not set SPI bitsPerWord(RD)...ioctl fail" << endl; return false;  }

    status_value = ioctl(spi_cs_fd, SPI_IOC_WR_MAX_SPEED_HZ, &spi_speed);
    if(status_value < 0) { cout << "Could not set SPI speed (WR)...ioctl fail" << endl; return false;  }

    status_value = ioctl(spi_cs_fd, SPI_IOC_RD_MAX_SPEED_HZ, &spi_speed);
    if(status_value < 0) { cout << "Could not set SPI speed (RD)...ioctl fail" << endl; return false;  }

    cout << "ADC SPI initialized successfully!" << endl;
    spi_initialized = true;
    return true;
}

bool TLV2548QDW::init()
{
    int result;
    unsigned char tx_buffer[2];
    unsigned char rx_buffer[2];

    cout << "Initializing TLV2548QDW..." << endl ;

    // Default Startup routine - data sheet recommendation - reset state
    memset(tx_buffer, 0, 2);
    tx_buffer[0] = 0xA0;
    tx_buffer[1] = 0x00;
    memset(rx_buffer, 0, 2);
    result = SpiWriteAndRead(tx_buffer, rx_buffer, 2);
    if (result < 0) {
        cout << "TLV2548QDW initialization failed!" << endl;
        return false;
    }
    sleep(1);

    // initialize the ADC to do SCKL short sampling (requires 4bit command + 12bit sampling
	// the Data will be displayed on the next transmission which can also be a new command
    memset(tx_buffer, 0, 2);
    tx_buffer[0] = 0xA0;
    tx_buffer[1] = 0x80;
    memset(rx_buffer, 0, 2);
    result = SpiWriteAndRead(tx_buffer, rx_buffer, 2);
    if (result < 0) {
        cout << "TLV2548QDW initialization failed!" << endl;
        return false;
    }
    sleep(1);

    cout << "Initialization of TLV2548QDW successfully!" << endl ;
    return true;
}

}

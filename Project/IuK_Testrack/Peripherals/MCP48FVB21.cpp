#include <iostream>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <cstring>

#include "MCP48FVB21.h"

#define DAC_WRITE 0x00
#define DAC_READ 0x03

#define TEMP_REG 0x00
#define CONFIG_REG 0x08

using namespace std;

namespace mcp48fvb21 {


MCP48FVB21::MCP48FVB21()
{
    spi_setup();
    init_dac();
}

MCP48FVB21& MCP48FVB21::get_instance()
{
    static MCP48FVB21 instance;
    return instance;
}

void MCP48FVB21::init_dac()
{
    write_register(CONFIG_REG, 0x0002);
}

void MCP48FVB21::test()
{
    int result;
    unsigned char tx_buffer[10];
    unsigned char rx_buffer[10];

    cout << "Testing connection..." << endl ;

    memset(tx_buffer, 0, 10);
    tx_buffer[0] = (0x08 << 3) | (DAC_WRITE << 1);
    tx_buffer[1] = 0;
    tx_buffer[2] = 2;
    memset(rx_buffer, 0, 10);
    result = SpiWriteAndRead(tx_buffer, rx_buffer, 3);
    cout << "SpiWriteAndRead result: " << result << endl;
    cout << "SPI data read tx: " << hex << "(" << (int)tx_buffer[0] << ") (" << (int)tx_buffer[1] << ") (" << (int)tx_buffer[2] << ")" << dec << endl;
    cout << "SPI data read rx: " << hex << "(" << (int)rx_buffer[0] << ") (" << (int)rx_buffer[1] << ") (" << (int)rx_buffer[2] << ")" << dec << endl;

    memset(tx_buffer, 0, 10);
    tx_buffer[0] = (0x00 << 3) | (DAC_WRITE << 1);
    tx_buffer[1] = 7;
    tx_buffer[2] = 7;
    memset(rx_buffer, 0, 10);
    result = SpiWriteAndRead(tx_buffer, rx_buffer, 3);

    cout << "SpiWriteAndRead result: " << result << endl;
    cout << "SPI data read tx: " << hex << "(" << (int)tx_buffer[0] << ") (" << (int)tx_buffer[1] << ") (" << (int)tx_buffer[2] << ")" << dec << endl;
    cout << "SPI data read rx: " << hex << "(" << (int)rx_buffer[0] << ") (" << (int)rx_buffer[1] << ") (" << (int)rx_buffer[2] << ")" << dec << endl;

    memset(tx_buffer, 0, 10);
    tx_buffer[0] = (0x00 << 3) | (DAC_READ << 1);
    tx_buffer[1] = 0;
    tx_buffer[2] = 0;
    memset(rx_buffer, 0, 10);
    result = SpiWriteAndRead(tx_buffer, rx_buffer, 3);
    cout << "SpiWriteAndRead result: " << result << endl;
    cout << "SPI data read tx: " << hex << "(" << (int)tx_buffer[0] << ") (" << (int)tx_buffer[1] << ") (" << (int)tx_buffer[2] << ")" << dec << endl;
    cout << "SPI data read rx: " << hex << "(" << (int)rx_buffer[0] << ") (" << (int)rx_buffer[1] << ") (" << (int)rx_buffer[2] << ")" << dec << endl;

}

uint16_t MCP48FVB21::get_vref_from_temp_input (int16_t temperature) {

    if (temperature < MIN_TEMP || temperature > MAX_TEMP) {
        cout << "Input temperature out of limits. Should be within -40c and +50c!" << endl;
        return 0;
    }

    return ui16_TempSim_DAC_LookupTable[(temperature+40)];
}

uint16_t MCP48FVB21::read_register(uint8_t adr)
{
    int result;
    unsigned char tx_buffer[10];
    unsigned char rx_buffer[10];

    //cout << "Reading register " << hex << (int)adr << "... value: ";

    memset(tx_buffer, 0, 10);
    tx_buffer[0] = (adr << 3) | (DAC_READ << 1);
    tx_buffer[1] = 0;
    tx_buffer[2] = 0;
    memset(rx_buffer, 0, 10);
    result = SpiWriteAndRead(tx_buffer, rx_buffer, 3);
    if (result < 0) {
        cout << "SPI read failed!" << endl;
        return 0;
    } else {
        uint16_t res = 0;
        res = rx_buffer[1];
        res <<= 8;
        res |= rx_buffer[2];
        return res;
    }
}

bool MCP48FVB21::write_temperature_register(int32_t temperature) {
    return write_register(TEMP_REG, get_vref_from_temp_input(temperature));
}

bool MCP48FVB21::write_register(uint8_t adr, uint16_t data)
{
    int result;
    unsigned char tx_buffer[10];
    unsigned char rx_buffer[10];


    memset(tx_buffer, 0, 10);
    tx_buffer[0] = (adr << 3) | (DAC_WRITE << 1);
    tx_buffer[1] = (data&0xff00)>>8;
    tx_buffer[2] = data&0x00ff;
    memset(rx_buffer, 0, 10);

    cout << "Writing to register " << hex << (int)adr << " / Data: " << (int)tx_buffer[0] << " " << (int)tx_buffer[1] << " " << (int)tx_buffer[2]  << dec << endl;

    result = SpiWriteAndRead(tx_buffer, rx_buffer, 3);

    if (result < 0) {
        cout << "SPI write failed!" << endl;
        return false;
    } else {
        return true;
    }
}

int MCP48FVB21::SpiWriteAndRead(unsigned char *TxData, unsigned char *RxData, int length)
{
	struct spi_ioc_transfer spi;
	memset(&spi, 0, sizeof spi);
	int retVal = -1;

	spi.tx_buf = (unsigned long)TxData;		//transmit from "data"
	spi.rx_buf = (unsigned long)RxData;		//receive into "data"
	spi.len = length;
	spi.delay_usecs = 100;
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

void MCP48FVB21::spi_setup() {
    int status_value = -1;

    spi_cs_fd = open(spidev, O_RDWR);
    if (spi_cs_fd < 0) { cout << "Error - Could not open SPI device" << endl; return; }

    status_value = ioctl(spi_cs_fd, SPI_IOC_WR_MODE, &spi_mode);
    if(status_value < 0) { cout << "Could not set SPIMode (WR)...ioctl fail" << endl; return; }

    status_value = ioctl(spi_cs_fd, SPI_IOC_RD_MODE, &spi_mode);
    if(status_value < 0) { cout << "Could not set SPIMode (RD)...ioctl fail" << endl; return; }

    status_value = ioctl(spi_cs_fd, SPI_IOC_WR_BITS_PER_WORD, &spi_bitsPerWord);
    if(status_value < 0) { cout << "Could not set SPI bitsPerWord (WR)...ioctl fail" << endl; return; }

    status_value = ioctl(spi_cs_fd, SPI_IOC_RD_BITS_PER_WORD, &spi_bitsPerWord);
    if(status_value < 0) { cout << "Could not set SPI bitsPerWord(RD)...ioctl fail" << endl; return;  }

    status_value = ioctl(spi_cs_fd, SPI_IOC_WR_MAX_SPEED_HZ, &spi_speed);
    if(status_value < 0) { cout << "Could not set SPI speed (WR)...ioctl fail" << endl; return;  }

    status_value = ioctl(spi_cs_fd, SPI_IOC_RD_MAX_SPEED_HZ, &spi_speed);
    if(status_value < 0) { cout << "Could not set SPI speed (RD)...ioctl fail" << endl; return;  }

    cout << "DAC SPI initialized successfully!" << endl;
}

} // namespace

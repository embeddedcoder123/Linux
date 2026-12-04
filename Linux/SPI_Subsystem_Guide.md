# Linux SPI Subsystem: Complete Beginner Project (Raspberry Pi + MCP3008)

**Audience:** Embedded C/Linux learners. **Target:** Raspberry Pi, Linux **5.5**, SPI0 chip-select 0, MCP3008 10-bit ADC. This single `.md` document includes a **complete teaching kernel SPI protocol driver**, a **C userspace application**, a **Device Tree overlay**, a **Makefile**, simple explanations, and a troubleshooting table with corrective actions.

## 1. What is SPI?

SPI stands for Serial Peripheral Interface. A Raspberry Pi SPI controller exchanges bits with an external device using clock and data wires. **Unlike I2C, SPI devices usually do not have bus addresses.** The controller selects a device using its **chip-select (CS)** line. SPI is typically full-duplex: every clock can shift one bit out and one bit in. [Linux 5.5 SPI documentation](https://www.kernel.org/doc/html/v5.5/driver-api/spi.html).

| Signal | Easy meaning | Pi SPI0 example |
|---|---|---|
| SCLK | Clock produced by controller | GPIO11, physical pin 23 |
| MOSI | Controller sends data to peripheral | GPIO10, pin 19 |
| MISO | Peripheral sends data to controller | GPIO9, pin 21 |
| CE0 / CS0 | Selects peripheral 0, normally active low | GPIO8, pin 24 |
| GND | Common reference | Physical pin 6 |

**I2C vs SPI:** I2C uses SDA/SCL and addresses (for example `1-0048`). SPI uses SCLK/MOSI/MISO/CS and a bus/chip-select pair (for example `spi0.0`). SPI is not automatically faster in every design; speed depends on hardware and settings.

### SPI modes

| Mode | CPOL (idle clock) | CPHA (sample timing) |
|---|---|---|
| 0 | 0 (low) | 0 (first edge) |
| 1 | 0 (low) | 1 (second edge) |
| 2 | 1 (high) | 0 (first edge) |
| 3 | 1 (high) | 1 (second edge) |

**For this MCP3008 example use SPI mode 0**, 8 bits per word, MSB first, 1 MHz maximum. MCP3008 also supports mode 3, but this project selects mode 0. See the [MCP3008 datasheet](https://cdn-shop.adafruit.com/datasheets/MCP3008.pdf).

## 2. Linux SPI subsystem architecture

| Layer | What it does | Example |
|---|---|---|
| Application | Asks to read an ADC value | `adc_app.c` |
| SPI protocol (client) driver | Knows MCP3008 command and result format | `mcp3008_learning.c` |
| SPI Core | Matches devices/drivers and queues transfers | `spi_sync_transfer()` |
| SPI controller driver | Programs SPI controller registers and DMA/FIFO | Raspberry Pi SPI controller driver |
| SPI controller hardware | Drives CS/SCLK/MOSI and receives MISO | Raspberry Pi SPI0 |
| SPI peripheral | Converts analog input and returns 10-bit result | MCP3008 |

### Important structures

- `struct spi_controller` / older `struct spi_master`: **one controller/bus**. Linux 5.5 commonly uses `spi_master` terminology in driver code.
- `struct spi_device`: **one peripheral**, for example bus 0 chip select 0. Contains `chip_select`, `mode`, `max_speed_hz`, and a pointer to its controller.
- `struct spi_driver`: **the client driver**, with `probe()`, `remove()`, matching tables.
- `struct spi_transfer`: **one actual data exchange** with `tx_buf`, `rx_buf`, `len`, speed, etc.
- `struct spi_message`: **a group of transfers** executed as a message; SPI Core manages chip select across transfers in the message.

### Compare I2C and SPI callbacks

| I2C project | SPI project |
|---|---|
| `struct i2c_client *client` | `struct spi_device *spi` |
| `struct i2c_driver` | `struct spi_driver` |
| `module_i2c_driver()` | `module_spi_driver()` |
| `i2c_transfer()` | `spi_sync_transfer()` or `spi_sync()` |
| `client->addr` (0x48) | `spi->chip_select` (0) |
| `/sys/bus/i2c/devices/1-0048` | `/sys/bus/spi/devices/spi0.0` |

## 3. What does our MCP3008 do?

MCP3008 is an **8-channel, 10-bit analog-to-digital converter (ADC)**. It converts analog voltage on channels CH0..CH7 into a number from **0 to 1023**. We will read **CH0** and print the result. We send a command on MOSI and receive conversion data on MISO during the same SPI transfer.

**Wiring for MCP3008 16-pin DIP, notch orientation verified against datasheet:**

| MCP3008 signal (DIP pin) | Raspberry Pi connection | Why |
|---|---|---|
| VDD (16) | 3.3 V, physical pin 1 | Digital power |
| VREF (15) | 3.3 V, physical pin 1 | Analog reference |
| AGND (14) | GND, physical pin 6 | Analog ground |
| DGND (9) | GND, physical pin 6 | Digital ground |
| CLK (13) | GPIO11/SCLK, physical pin 23 | SPI clock |
| DIN (11) | GPIO10/MOSI, physical pin 19 | Command input |
| DOUT (12) | GPIO9/MISO, physical pin 21 | ADC result output |
| CS/SHDN (10) | GPIO8/CE0, physical pin 24 | Chip select |
| CH0 (1) | 0..3.3 V analog signal | Input to measure |

**Safety:** Verify your chip package and pin 1 orientation. Do not connect an analog input above VDD or below ground. Use common ground and suitable decoupling near the chip. A floating CH0 produces meaningless readings. For a first test, connect CH0 to GND (near 0), then to 3.3 V (near 1023), never to 5 V.

### Three-byte read protocol

To read channel 0, transmit:

```text
TX byte 0: 0x01  (start bit)
TX byte 1: 0x80  (single-ended, CH0)
TX byte 2: 0x00  (dummy clocks to receive result)
```

Received bytes include unused bits; extract the result:

```c
raw = ((rx[1] & 0x03) << 8) | rx[2];
```

This gives a value from 0 to 1023. The three bytes are transferred together so CS remains asserted for the entire command/response. See the [MCP3008 datasheet](https://cdn-shop.adafruit.com/datasheets/MCP3008.pdf).

## 4. Project files

Copy each code block below into its named file:

```text
spi_mcp3008_project/
    mcp3008_learning.c
    adc_app.c
    mcp3008-learning-overlay.dts
    Makefile
```

## File: `mcp3008_learning.c`

```c
// SPDX-License-Identifier: GPL-2.0
/* Linux 5.5 SPI protocol/client driver: MCP3008 ADC, SPI0 CS0.
 * Reads channels 0..7 using a full-duplex 3-byte SPI transfer.
 * Exposes sysfs attribute channel0_raw for a small teaching application.
 * This is an educational example, not a replacement for the upstream IIO driver.
 */
#include <linux/module.h>
#include <linux/spi/spi.h>
#include <linux/device.h>
#include <linux/sysfs.h>
#include <linux/errno.h>

/* Read a selected ADC channel. The MCP3008 is 10-bit, so 0..1023. */
static int mcp3008_read_channel(struct spi_device *spi, unsigned int channel)
{
    /* Command: START bit, single-ended mode, channel selection. */
    u8 tx[3] = { 0x01, (u8)((0x08 | channel) << 4), 0x00 };
    u8 rx[3] = { 0 };
    struct spi_transfer transfer = {
        .tx_buf = tx,       /* Bytes sent on MOSI */
        .rx_buf = rx,       /* Bytes received on MISO */
        .len = sizeof(tx), /* 3 bytes = 24 SPI clock cycles */
    };
    int ret;

    if (channel > 7)
        return -EINVAL;

    /* spi_sync_transfer() submits a synchronous SPI message.
     * SPI Core invokes the controller driver, which controls SCLK/CS/MOSI/MISO.
     * CS stays asserted for the three bytes of this single transfer.
     */
    ret = spi_sync_transfer(spi, &transfer, 1);
    if (ret)
        return ret;

    /* Only the lowest 2 bits of rx[1] and all 8 bits of rx[2]
     * contain the 10-bit ADC result. Ignore the other received bits.
     */
    return ((rx[1] & 0x03) << 8) | rx[2];
}

/* cat /sys/bus/spi/devices/spi0.0/channel0_raw invokes this callback. */
static ssize_t channel0_raw_show(struct device *dev,
                                 struct device_attribute *attr, char *buf)
{
    struct spi_device *spi = to_spi_device(dev);
    int value = mcp3008_read_channel(spi, 0);

    if (value < 0)
        return value;
    return scnprintf(buf, PAGE_SIZE, "%d\n", value);
}
static DEVICE_ATTR_RO(channel0_raw);

/* Linux 5.5 SPI probe signature: one spi_device argument. */
static int mcp3008_probe(struct spi_device *spi)
{
    int ret;

    dev_info(&spi->dev, "probe: bus=%d chip-select=%u\n",
             spi->master->bus_num, spi->chip_select);

    /* Device Tree supplies spi-max-frequency; choose mode 0, 8-bit words. */
    spi->mode = SPI_MODE_0;
    spi->bits_per_word = 8;
    ret = spi_setup(spi);
    if (ret) {
        dev_err(&spi->dev, "spi_setup failed: %d\n", ret);
        return ret;
    }

    /* Publish a simple sysfs file for userspace. */
    ret = device_create_file(&spi->dev, &dev_attr_channel0_raw);
    if (ret)
        return ret;

    dev_info(&spi->dev, "ready: channel0_raw sysfs file created\n");
    return 0;
}

static int mcp3008_remove(struct spi_device *spi)
{
    device_remove_file(&spi->dev, &dev_attr_channel0_raw);
    dev_info(&spi->dev, "driver removed\n");
    return 0;
}

/* Device Tree matching: must equal the overlay's compatible string. */
static const struct of_device_id mcp3008_of_match[] = {
    { .compatible = "learning,mcp3008-demo" },
    { }
};
MODULE_DEVICE_TABLE(of, mcp3008_of_match);

/* Alternative SPI device-name matching; not both required to match. */
static const struct spi_device_id mcp3008_ids[] = {
    { "mcp3008_learning", 0 },
    { }
};
MODULE_DEVICE_TABLE(spi, mcp3008_ids);

static struct spi_driver mcp3008_driver = {
    .driver = {
        .name = "mcp3008_learning",
        .of_match_table = mcp3008_of_match,
    },
    .probe = mcp3008_probe,
    .remove = mcp3008_remove,
    .id_table = mcp3008_ids,
};
module_spi_driver(mcp3008_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("SPI learning example");
MODULE_DESCRIPTION("Educational MCP3008 SPI ADC client driver");
```

## File: `adc_app.c`

```c
/* Userspace application reads the sysfs file created by our SPI driver.
 * It does not open /dev/spidev0.0: our kernel protocol driver owns the device.
 */
#include <stdio.h>
#include <stdlib.h>

#define ADC_PATH "/sys/bus/spi/devices/spi0.0/channel0_raw"

int main(void)
{
    FILE *file = fopen(ADC_PATH, "r");
    int raw;

    if (!file) {
        perror("Open SPI ADC sysfs attribute");
        return EXIT_FAILURE;
    }
    if (fscanf(file, "%d", &raw) != 1) {
        fprintf(stderr, "Could not read ADC result\n");
        fclose(file);
        return EXIT_FAILURE;
    }
    fclose(file);

    /* ADC range: 0..1023. Voltage depends on VREF.
     * With VREF = 3.3V, approximate millivolts = raw * 3300 / 1024.
     */
    printf("ADC channel 0: %d / 1023\n", raw);
    printf("Approx voltage at VREF=3.3V: %.3f V\n",
           raw * 3.3 / 1024.0);
    return EXIT_SUCCESS;
}
```

## File: `mcp3008-learning-overlay.dts`

```dts
/dts-v1/;
/plugin/;

/* Raspberry Pi SPI0 CS0 MCP3008 teaching device.
 * Ensure the base board Device Tree provides label spi0.
 */
/ {
    compatible = "brcm,bcm2835";
    fragment@0 {
        target = <&spi0>;
        __overlay__ {
            status = "okay";
            #address-cells = <1>;
            #size-cells = <0>;

            /* On some Pi base DTs spidev already occupies CS0.
             * Disable it before creating the learning device.
             */
            spidev@0 { status = "disabled"; };

            adc@0 {
                compatible = "learning,mcp3008-demo";
                reg = <0>;                     /* Chip select 0 */
                spi-max-frequency = <1000000>; /* 1 MHz for learning */
                status = "okay";
            };
        };
    };
};
```

## File: `Makefile`

```makefile
# Use the matching kernel build tree for Linux 5.5 on your Raspberry Pi.
KDIR ?= /lib/modules/$(shell uname -r)/build
obj-m += mcp3008_learning.o
.PHONY: all module app clean
all: module app
module:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules
app:
	$(CC) -Wall -Wextra -O2 -o adc_app adc_app.c
clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
	rm -f adc_app
```

## 5. Code explained step by step

### Step 1: Device Tree creates the SPI device

`target = <&spi0>` selects the Raspberry Pi SPI0 controller. `reg = <0>` selects **CS0**. `compatible = "learning,mcp3008-demo"` identifies the peripheral for driver matching. `spi-max-frequency = <1000000>` limits the clock to 1 MHz. The overlay disables an existing `spidev@0` child if present so the same CS0 is not claimed twice. **Check the active base Device Tree:** the `spidev@0` node name and layout can differ by BSP.

### Step 2: SPI Core creates `struct spi_device`

Linux creates a device such as `spi0.0`. The `0.0` means **SPI bus 0, chip select 0**, not an I2C address. The device can exist in sysfs without the ADC electrically responding.

### Step 3: Driver matching and `probe()`

The overlay's `compatible` string matches the `of_device_id` table. Another `spi_device_id` table supports traditional SPI device-name matching. **Both tables do not have to match.** The matching driver gets a `struct spi_device *spi` passed automatically to `probe()`.

In `probe()`, our driver sets mode 0 and 8-bit words, calls `spi_setup()`, then creates `channel0_raw`. `probe()` returning zero means successful binding, **not proof of a working ADC**. We intentionally test actual communication when userspace reads the attribute.

### Step 4: The application reads sysfs

`fopen("/sys/bus/spi/devices/spi0.0/channel0_raw", "r")` opens the attribute. `fscanf()` triggers the kernel's `channel0_raw_show()` callback. That callback calls `mcp3008_read_channel(spi, 0)`.

### Step 5: SPI transfer and data decoding

`struct spi_transfer` holds TX bytes, RX buffer, and length. `spi_sync_transfer(spi, &transfer, 1)` makes SPI Core run the transfer synchronously. Controller driver operates the physical wires. We combine 10 result bits and return the value through sysfs.

### Step 6: Why not `/dev/spidev0.0`?

**Two different designs exist:**

1. **Kernel protocol driver (this project):** MCP3008 driver owns `spi0.0`; application reads its sysfs attribute. `/dev/spidev0.0` is **not required and normally will not exist for this device**.
2. **Userspace SPI prototype:** Bind the `spidev` driver and use `/dev/spidev0.0` with `ioctl(SPI_IOC_MESSAGE(...))`. Do not bind both drivers to the same device. Production MCP3008 applications normally use Linux's existing IIO driver rather than this learning driver. [Kernel spidev documentation](https://docs.kernel.org/spi/spidev.html).

## 6. Build and run on Raspberry Pi

### Step A: Enable SPI0

Check the active Raspberry Pi firmware boot config. Depending on your image it may be `/boot/config.txt` or `/boot/firmware/config.txt`. For firmware-based Raspberry Pi boot, add:

```ini
dtparam=spi=on
```

**Do not assume** `/dev/spidev0.0` must exist for our custom driver. That device node is specifically for the spidev userspace driver.

### Step B: Compile overlay

```bash
dtc -@ -I dts -O dtb -o mcp3008-learning.dtbo mcp3008-learning-overlay.dts
```

Copy the `.dtbo` into the active firmware overlay directory, e.g. `/boot/overlays/`, then add to the active `config.txt`:

```ini
dtoverlay=mcp3008-learning
```

Reboot. If the base DT has a different CS0 node, adapt the overlay accordingly. Do not have two enabled children with `reg = <0>`.

### Step C: Build module and application

You need a **kernel build tree matching the running Linux 5.5 kernel**, plus GCC and Make. On Yocto use the matching BSP kernel build environment or SDK.

```bash
uname -r
ls -ld /lib/modules/$(uname -r)/build
make
```

Expected: `mcp3008_learning.ko` and `adc_app`.

### Step D: Load and verify

```bash
sudo insmod ./mcp3008_learning.ko
ls /sys/bus/spi/devices/
ls /sys/bus/spi/drivers/
readlink /sys/bus/spi/devices/spi0.0/driver
sudo dmesg | grep -i mcp3008
```

A successful bind points to `.../drivers/mcp3008_learning`.

### Step E: Read ADC

```bash
cat /sys/bus/spi/devices/spi0.0/channel0_raw
./adc_app
```

Example **illustrative** output:

```text
ADC channel 0: 512 / 1023
Approx voltage at VREF=3.3V: 1.650 V
```

The actual result depends on the CH0 voltage and VREF. The conversion is an approximation, not a calibrated voltage measurement.

### Step F: Remove driver during testing

```bash
sudo rmmod mcp3008_learning
```

Do this only when no application is using its sysfs attribute. For normal boot-time operation, install the module in the matching `/lib/modules/$(uname -r)/` tree, run `depmod`, and arrange module autoload or `modprobe`.

## 7. Debugging: observation, path, command, action

| Observation | Path to check | Command | What it means | Action to take |
|---|---|---|---|---|
| No SPI controller | `/sys/class/spi_master/` | `ls /sys/class/spi_master/` | SPI0 controller not registered | Enable `dtparam=spi=on`, verify controller driver and boot DT, reboot. |
| No `spi0.0` | `/sys/bus/spi/devices/` | `ls /sys/bus/spi/devices/` | Client device not created | Check overlay installed/applied, `reg=<0>`, correct SPI controller. |
| ADC DT node missing | `/proc/device-tree/` | `find /proc/device-tree -name 'adc@0'` | Overlay not applied | Check active `config.txt`, overlay directory, and reboot. |
| Driver not registered | `/sys/bus/spi/drivers/` | `ls /sys/bus/spi/drivers/` | Module not loaded | `sudo insmod ./mcp3008_learning.ko`; inspect `dmesg`. |
| Device exists but no driver link | `/sys/bus/spi/devices/spi0.0/driver` | `readlink /sys/bus/spi/devices/spi0.0/driver` | Not bound | Compare `compatible`, check probe errors and whether spidev owns CS0. |
| Bound to `spidev` instead | `/sys/bus/spi/devices/spi0.0/driver` | `readlink /sys/bus/spi/devices/spi0.0/driver` | Wrong driver owns peripheral | Fix overlay so spidev CS0 node is disabled and learning node is enabled; reboot. |
| `probe()` fails | Kernel log | `dmesg | grep -i mcp3008` | Setup/sysfs failure | Check return code from `spi_setup()` and `device_create_file()`. |
| Driver bound but attribute missing | `/sys/bus/spi/devices/spi0.0/` | `ls /sys/bus/spi/devices/spi0.0/` | Sysfs setup problem | Verify `DEVICE_ATTR_RO` and `device_create_file()` succeeded. |
| Attribute exists, values wrong | `/sys/bus/spi/devices/spi0.0/channel0_raw` | `cat /sys/bus/spi/devices/spi0.0/channel0_raw` | Protocol/wiring/voltage problem | Check CS, SCLK, MOSI, MISO, mode 0, CH0 voltage, VREF and power. |
| Module invalid format | `/lib/modules/$(uname -r)/` | `uname -r; modinfo ./mcp3008_learning.ko` | Kernel mismatch | Rebuild for exact target kernel/config. |
| No `/dev/spidev0.0` | `/dev/` | `ls /dev/spidev*` | Expected with custom kernel protocol driver | Use our sysfs file; do not require spidev for this design. |

### Debug in this order

1. **Controller exists?** `ls /sys/class/spi_master/`
2. **Device exists?** `ls /sys/bus/spi/devices/`
3. **Driver registered?** `ls /sys/bus/spi/drivers/`
4. **Bound?** `readlink /sys/bus/spi/devices/spi0.0/driver`
5. **Sysfs file exists?** `ls /sys/bus/spi/devices/spi0.0/channel0_raw`
6. **Real read works?** `cat /sys/bus/spi/devices/spi0.0/channel0_raw`
7. **Logs?** `sudo dmesg | grep -iE 'spi|mcp3008|probe'`

**Unlike I2C, SPI has no ACK mechanism.** A transfer returning success often only proves the controller clocked bytes, not that the peripheral is wired correctly. Validate known CH0 input voltages to verify the sensor.

## 8. Yocto integration overview

1. Enable `CONFIG_SPI`, Raspberry Pi SPI controller support, and required pinctrl in your kernel configuration.
2. Put `mcp3008_learning.c` and its Makefile in a recipe using `inherit module` (or integrate into the kernel tree).
3. Put `adc_app.c` in an application recipe; compile with `${CC}` and install into `${bindir}`.
4. Compile `mcp3008-learning-overlay.dts` into `.dtbo` and deploy it into the firmware boot partition's overlay directory.
5. Add `dtoverlay=mcp3008-learning` to the firmware boot configuration and ensure SPI0 is enabled.
6. Add module and application packages to `IMAGE_INSTALL`, reboot, and check `/sys/bus/spi/devices/spi0.0`.

The exact `.bb` recipe and boot deployment variables depend on your `MACHINE`, meta-raspberrypi revision, and kernel provider. This guide explains the architecture; it does not claim a one-size-fits-all Yocto recipe.

## 9. Important production notes

- This is a **teaching driver**. For real MCP3008 applications, prefer the existing Linux **IIO ADC driver** (`mcp320x` family, depending on your kernel configuration and supported chip).
- The custom `channel0_raw` sysfs file is educational; standard IIO attributes are better for production.
- The sample reads only CH0 through sysfs, but the helper accepts channels 0..7.
- SPI bus and chip-select numbers can differ on other Raspberry Pi models and overlays.
- Code was prepared for Linux 5.5 APIs but **has not been built against your exact Raspberry Pi kernel or tested on hardware**.

## 10. Interview-ready summary

> Device Tree describes an SPI peripheral by its controller, chip select, compatible string, and maximum clock. Linux SPI Core creates a `spi_device`, matches a `spi_driver`, and calls `probe()`. The protocol driver builds `spi_transfer` messages and calls `spi_sync_transfer()`. SPI Core dispatches to the controller driver, which generates CS/SCLK/MOSI/MISO signaling. Userspace can access results through a suitable kernel interface such as IIO or a teaching sysfs attribute.

## Sources

- [Linux 5.5 SPI driver API](https://www.kernel.org/doc/html/v5.5/driver-api/spi.html)
- [Linux SPI userspace API and spidev](https://docs.kernel.org/spi/spidev.html)
- [MCP3008 datasheet](https://cdn-shop.adafruit.com/datasheets/MCP3008.pdf)

# Linux I2C Subsystem: Complete Beginner Project (Raspberry Pi + TMP102)

**Target:** Raspberry Pi, Linux kernel **5.5**, TMP102 sensor at I2C bus 1, 7-bit address `0x48`.

This is **one Markdown learning file** containing the full **kernel client driver**, **userspace C application**, **Device Tree overlay**, **Makefile**, setup, and debugging instructions. Copy each labeled code block into its named source file to build it.

> **Important distinction:** We implement an **I2C client driver**, not the Raspberry Pi I2C adapter driver. Linux already has a controller driver such as `i2c-bcm2835`.
>
> **Read vs write:** The temperature register is read-only. The project writes the **high-temperature alert threshold**, not the measured temperature.

## 1. First understand the Linux I2C layers

| Layer | Very simple meaning | Example |
|---|---|---|
| Userspace application | Asks for temperature | `temp_app.c` |
| I2C client driver | Understands TMP102 registers | `tmp102_learning.c` |
| I2C Core | Connects client driver with adapter driver | `i2c_transfer()` |
| I2C adapter driver | Controls Raspberry Pi I2C controller | `i2c-bcm2835` |
| I2C controller hardware | Generates clock/data on pins | SDA and SCL |
| I2C device | Replies with temperature data | TMP102 at `0x48` |

### How one temperature read happens

1. Application reads `/sys/bus/i2c/devices/1-0048/temp_millicelsius`.
2. Linux invokes our `temp_millicelsius_show()` callback.
3. Our client driver creates two `struct i2c_msg` messages and calls `i2c_transfer()`.
4. I2C Core calls the registered adapter's transfer callback (`master_xfer`).
5. Adapter driver programs the controller hardware; controller sends register address and reads two bytes.
6. TMP102 responds; driver converts register bits into millidegrees Celsius.
7. Application prints the temperature.

### Three important structures

- **`struct i2c_adapter`**: one bus, such as bus 1.
- **`struct i2c_client`**: one device on a bus, such as TMP102 at `0x48`.
- **`struct i2c_driver`**: the software driver with matching tables and `probe()` callback.

**Example:** Two sensors at `0x48` and `0x49` on bus 1 have **different clients**, but can share the **same adapter and driver**. `probe()` is called separately for each successfully matched device.

## 2. Hardware connections

| TMP102 breakout pin | Raspberry Pi 40-pin header | Why |
|---|---|---|
| VCC | Pin 1 (3.3 V) | Sensor power |
| GND | Pin 6 (GND) | Common ground |
| SDA | Pin 3 (GPIO2/SDA1) | Data |
| SCL | Pin 5 (GPIO3/SCL1) | Clock |
| ADD0 | GND | Select address `0x48` |

Check your breakout's real pinout and pull-up resistors. **Never connect 5 V I2C logic directly to Raspberry Pi GPIO.**

## 3. Complete Device Tree overlay

**File: `tmp102-learning-overlay.dts`**

```dts
/dts-v1/;
/plugin/;

/*
 * This file tells Linux that a TMP102-like learning device is
 * connected to the Raspberry Pi's I2C1 controller at address 0x48.
 * It does NOT itself read the temperature or execute probe().
 */
/ {
    compatible = "brcm,bcm2835";

    fragment@0 {
        /* &i2c1 is a label defined in the Raspberry Pi base Device Tree. */
        target = <&i2c1>;

        __overlay__ {
            /* Make this controller available. */
            status = "okay";
            #address-cells = <1>;
            #size-cells = <0>;

            temperature-sensor@48 {
                /* Must match an entry in the client's of_match_table. */
                compatible = "learning,tmp102-demo";

                /* Hardware's 7-bit I2C slave address. */
                reg = <0x48>;
                status = "okay";
            };
        };
    };
};
```

**What happens at boot?** Firmware applies the overlay, Linux registers the adapter, then the I2C Core creates an `i2c_client` for `1-0048`. It can exist in sysfs **even if the physical sensor is disconnected**. The sensor only becomes usable if the correct driver binds and transfers work.

## 4. Complete Linux kernel I2C client driver

**File: `tmp102_learning.c`**

```c
// SPDX-License-Identifier: GPL-2.0
/*
 * Educational TMP102 I2C client driver for Linux 5.5.
 *
 * What we implement:
 *   - probe/remove callbacks
 *   - register reads/writes using i2c_transfer()
 *   - read measured temperature (register 0x00)
 *   - read/write high alert threshold (register 0x03)
 *   - sysfs files for a simple userspace program
 *
 * This example assumes TMP102 NORMAL 12-bit mode (EM=0).
 * It does not configure ALERT behavior, power management, or extended mode.
 */
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/sysfs.h>
#include <linux/errno.h>

#define TMP102_TEMP_REG   0x00  /* Measured temperature: read-only */
#define TMP102_THIGH_REG  0x03  /* High temperature alert threshold */

/*
 * Read a 16-bit register from TMP102.
 *
 * Message 0: WRITE one byte: which register do we want?
 * Message 1: READ two bytes from that register.
 * The I2C adapter generates a repeated START between the messages.
 */
static int tmp102_read16(struct i2c_client *client, u8 reg, u16 *result)
{
    u8 bytes[2];
    struct i2c_msg msgs[2] = {
        {
            .addr = client->addr,     /* 0x48, from the client */
            .flags = 0,               /* Write direction */
            .len = 1,                 /* One register-pointer byte */
            .buf = &reg,
        },
        {
            .addr = client->addr,
            .flags = I2C_M_RD,        /* Read direction */
            .len = sizeof(bytes),     /* TMP102 register is 2 bytes */
            .buf = bytes,
        },
    };
    int ret;

    /* Core delegates to the adapter driver, which controls SDA/SCL. */
    ret = i2c_transfer(client->adapter, msgs, ARRAY_SIZE(msgs));
    if (ret < 0)
        return ret;                   /* Error such as NACK or timeout */
    if (ret != ARRAY_SIZE(msgs))
        return -EIO;                  /* Not all messages transferred */

    /* TMP102 sends the most-significant byte first. */
    *result = ((u16)bytes[0] << 8) | bytes[1];
    return 0;
}

/*
 * Write a 16-bit register.
 * Send register pointer + most-significant byte + least-significant byte.
 * Example: writing register 0x03 changes the high alert threshold.
 */
static int tmp102_write16(struct i2c_client *client, u8 reg, u16 value)
{
    u8 payload[3] = { reg, (u8)(value >> 8), (u8)value };
    struct i2c_msg msg = {
        .addr = client->addr,
        .flags = 0,
        .len = sizeof(payload),
        .buf = payload,
    };
    int ret = i2c_transfer(client->adapter, &msg, 1);

    if (ret < 0)
        return ret;
    return ret == 1 ? 0 : -EIO;
}

/*
 * TMP102 normal mode: 12-bit signed temperature in bits [15:4].
 * One count = 0.0625 C = 62.5 millidegrees Celsius.
 *
 * Example: 0x1900 -> 0x190 = 400 counts -> 25,000 mC = 25 C.
 * Sign conversion below also handles negative temperatures.
 */
static int tmp102_raw_to_mc(u16 raw)
{
    s16 signed_raw = (s16)raw;
    int counts = signed_raw / 16;  /* Value is aligned to 16 counts. */
    return counts * 1000 / 16;
}

/* Convert millidegrees C back into a signed 12-bit threshold register. */
static u16 tmp102_mc_to_raw(int mc)
{
    int counts = DIV_ROUND_CLOSEST(mc * 16, 1000);

    /* Multiplication works for both positive and negative values. */
    return (u16)(counts * 16);
}

/*
 * sysfs READ callback.
 * 'cat .../temp_millicelsius' makes Linux call this function.
 */
static ssize_t temp_millicelsius_show(struct device *dev,
                                     struct device_attribute *attr, char *buf)
{
    struct i2c_client *client = to_i2c_client(dev);
    u16 raw;
    int ret = tmp102_read16(client, TMP102_TEMP_REG, &raw);

    if (ret)
        return ret;

    /* Return text such as "25000\n" to userspace. */
    return scnprintf(buf, PAGE_SIZE, "%d\n", tmp102_raw_to_mc(raw));
}
static DEVICE_ATTR_RO(temp_millicelsius);

/* Read the current high-temperature alert threshold. */
static ssize_t high_limit_millicelsius_show(struct device *dev,
                                           struct device_attribute *attr,
                                           char *buf)
{
    struct i2c_client *client = to_i2c_client(dev);
    u16 raw;
    int ret = tmp102_read16(client, TMP102_THIGH_REG, &raw);

    if (ret)
        return ret;
    return scnprintf(buf, PAGE_SIZE, "%d\n", tmp102_raw_to_mc(raw));
}

/*
 * sysfs WRITE callback.
 * 'echo 30000 | sudo tee .../high_limit_millicelsius'
 * requests a 30 C HIGH ALERT threshold. It does not set the
 * measured temperature, which is read-only.
 */
static ssize_t high_limit_millicelsius_store(struct device *dev,
                                            struct device_attribute *attr,
                                            const char *buf, size_t count)
{
    struct i2c_client *client = to_i2c_client(dev);
    int mc, ret;

    /* Convert the text written by userspace into an integer. */
    ret = kstrtoint(buf, 10, &mc);
    if (ret)
        return ret;

    /* Limit requested temperature to TMP102's supported range. */
    if (mc < -55000 || mc > 125000)
        return -ERANGE;

    ret = tmp102_write16(client, TMP102_THIGH_REG,
                         tmp102_mc_to_raw(mc));
    if (ret)
        return ret;

    return count; /* Number of input bytes accepted. */
}
static DEVICE_ATTR_RW(high_limit_millicelsius);

/* List the two sysfs files our driver will create. */
static struct attribute *tmp102_attrs[] = {
    &dev_attr_temp_millicelsius.attr,
    &dev_attr_high_limit_millicelsius.attr,
    NULL,
};
static const struct attribute_group tmp102_attr_group = {
    .attrs = tmp102_attrs,
};

/*
 * Called once for each matching device when Linux binds the driver.
 * 'client' is created by the I2C Core and contains bus/address info.
 * Linux 5.5 uses the two-argument probe callback.
 */
static int tmp102_probe(struct i2c_client *client,
                        const struct i2c_device_id *id)
{
    u16 raw;
    int ret;

    dev_info(&client->dev, "probe started: bus=%d addr=0x%02x\n",
             client->adapter->nr, client->addr);

    /* Our driver requires an adapter that supports i2c_transfer(). */
    if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C))
        return -EOPNOTSUPP;

    /* Try reading the sensor before exposing sysfs attributes. */
    ret = tmp102_read16(client, TMP102_TEMP_REG, &raw);
    if (ret) {
        dev_err(&client->dev, "temperature register read failed: %d\n", ret);
        return ret;
    }

    /* Expose temp_millicelsius and high_limit_millicelsius. */
    ret = sysfs_create_group(&client->dev.kobj, &tmp102_attr_group);
    if (ret)
        return ret;

    dev_info(&client->dev, "probe success; initial temp=%d mC\n",
             tmp102_raw_to_mc(raw));
    return 0; /* 0 means successful binding. */
}

/* Called when Linux unbinds the driver from this client. */
static int tmp102_remove(struct i2c_client *client)
{
    sysfs_remove_group(&client->dev.kobj, &tmp102_attr_group);
    dev_info(&client->dev, "driver removed\n");
    return 0;
}

/*
 * METHOD 1: Device Tree matching.
 * This string must match the overlay's compatible property.
 */
static const struct of_device_id tmp102_of_match[] = {
    { .compatible = "learning,tmp102-demo" },
    { }
};
MODULE_DEVICE_TABLE(of, tmp102_of_match);

/*
 * METHOD 2: Traditional I2C device-name matching.
 * For example, manual registration with:
 * echo tmp102_learning 0x48 > /sys/bus/i2c/devices/i2c-1/new_device
 *
 * BOTH matching tables are NOT required to match. One is enough.
 */
static const struct i2c_device_id tmp102_i2c_ids[] = {
    { "tmp102_learning", 0 },
    { }
};
MODULE_DEVICE_TABLE(i2c, tmp102_i2c_ids);

/* Register our callbacks and the two optional matching methods. */
static struct i2c_driver tmp102_driver = {
    .driver = {
        .name = "tmp102_learning",
        .of_match_table = tmp102_of_match,
    },
    .probe = tmp102_probe,
    .remove = tmp102_remove,
    .id_table = tmp102_i2c_ids,
};

/* Registers driver at module load; unregisters it at unload. */
module_i2c_driver(tmp102_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Beginner TMP102 I2C client driver with sysfs");
MODULE_AUTHOR("Linux I2C learning example");
```

### Driver code explained in simple words

| Code | What it means |
|---|---|
| `client->addr` | Which sensor address should be used? |
| `client->adapter` | Which I2C bus should send the messages? |
| `struct i2c_msg` | What bytes should be written or read? |
| `i2c_transfer()` | Ask Linux I2C Core to perform a bus transaction. |
| `tmp102_probe()` | Start using a matched sensor; test it and create sysfs files. |
| `tmp102_remove()` | Remove files when driver unbinds. |
| `of_match_table` | Match a sensor declared in Device Tree. |
| `id_table` | Match a sensor registered by an I2C device name. |
| `MODULE_DEVICE_TABLE()` | Publish module aliases for automatic module loading. |

**Why two matching tables?** A driver can be used with Device Tree **or** with name-based I2C device creation. Both do not need to match. The same `probe()` handles either case. For a Device Tree match, the `id` argument in a Linux 5.5 probe may be `NULL`, so our driver uses `client` rather than dereferencing `id`.

## 5. Complete userspace C application

**File: `temp_app.c`**

This program does **not** open `/dev/i2c-1`. It uses sysfs files created by the kernel driver. This is a simple way to learn the difference between application and driver.

```c
/*
 * Userspace TMP102 application.
 *
 * Usage:
 *   ./temp_app read
 *   ./temp_app get-limit
 *   sudo ./temp_app set-limit 30000
 *
 * 30000 millidegrees Celsius = 30 C.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define TEMP_FILE "/sys/bus/i2c/devices/1-0048/temp_millicelsius"
#define LIMIT_FILE "/sys/bus/i2c/devices/1-0048/high_limit_millicelsius"

/* Read an integer from a sysfs attribute. */
static int read_value(const char *path, int *value)
{
    FILE *fp = fopen(path, "r");
    if (!fp) {
        perror(path);
        return -1;
    }
    if (fscanf(fp, "%d", value) != 1) {
        fprintf(stderr, "Could not read integer from %s\n", path);
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return 0;
}

/* Write a millidegree value to a sysfs attribute. */
static int write_value(const char *path, int value)
{
    FILE *fp = fopen(path, "w");
    if (!fp) {
        perror(path);
        return -1;
    }
    if (fprintf(fp, "%d\n", value) < 0) {
        perror("write");
        fclose(fp);
        return -1;
    }
    if (fclose(fp) != 0) {
        perror("close");
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int value;
    char *end;
    long requested;

    if (argc == 2 && strcmp(argv[1], "read") == 0) {
        /* Kernel's show() callback performs the actual I2C read. */
        if (read_value(TEMP_FILE, &value))
            return 1;
        printf("Temperature: %.4f C (%d mC)\n", value / 1000.0, value);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "get-limit") == 0) {
        if (read_value(LIMIT_FILE, &value))
            return 1;
        printf("High alert threshold: %.4f C (%d mC)\n",
               value / 1000.0, value);
        return 0;
    }

    if (argc == 3 && strcmp(argv[1], "set-limit") == 0) {
        /* Reject malformed numbers instead of silently accepting them. */
        errno = 0;
        requested = strtol(argv[2], &end, 10);
        if (errno || end == argv[2] || *end != '\0' ||
            requested < -55000 || requested > 125000) {
            fprintf(stderr, "Use an integer from -55000 to 125000 mC\n");
            return 2;
        }
        if (write_value(LIMIT_FILE, (int)requested))
            return 1;
        puts("High alert threshold written. Read it back to confirm.");
        return 0;
    }

    fprintf(stderr, "Usage: %s read | get-limit | set-limit <mC>\n", argv[0]);
    return 2;
}
```

### What is the relationship between app and driver?

| Application action | Kernel function | Hardware operation |
|---|---|---|
| `./temp_app read` | `temp_millicelsius_show()` | Read register `0x00` |
| `./temp_app get-limit` | `high_limit_millicelsius_show()` | Read register `0x03` |
| `sudo ./temp_app set-limit 30000` | `high_limit_millicelsius_store()` | Write register `0x03` |

## 6. Makefile

**File: `Makefile`**

```makefile
# Use the build tree for the EXACT running kernel.
KDIR ?= /lib/modules/$(shell uname -r)/build

# Kernel build system creates tmp102_learning.ko from tmp102_learning.c.
obj-m += tmp102_learning.o

.PHONY: all module app clean
all: module app

module:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

app:
	$(CC) -Wall -Wextra -O2 -o temp_app temp_app.c

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
	rm -f temp_app
```

**Important:** The recipe command lines under `module`, `app`, and `clean` must begin with a **TAB**, not spaces.

## 7. Build and install: step by step

### Step A: Check the running kernel and I2C bus

```bash
uname -r
ls /sys/class/i2c-adapter/
ls -ld /lib/modules/$(uname -r)/build
```

Install a compiler, `make`, `dtc`, and **headers/build tree matching the exact running kernel**. On Yocto, use the matching SDK/kernel build environment rather than unrelated desktop headers.

### Step B: Save the four code blocks

```text
tmp102_project/
    tmp102_learning.c
    temp_app.c
    tmp102-learning-overlay.dts
    Makefile
```

### Step C: Build the module and application

```bash
make
```

Expected outputs include `tmp102_learning.ko` and `temp_app`.

### Step D: Compile the overlay

```bash
dtc -@ -I dts -O dtb -o tmp102-learning.dtbo tmp102-learning-overlay.dts
```

### Step E: Install the overlay

On Raspberry Pi images using `/boot/overlays/` and `/boot/config.txt`:

```bash
sudo cp tmp102-learning.dtbo /boot/overlays/
sudo nano /boot/config.txt
```

Add:

```ini
dtparam=i2c_arm=on
dtoverlay=tmp102-learning
```

**Other images** use `/boot/firmware/overlays/` and `/boot/firmware/config.txt`. Find and modify the **active firmware boot partition**, not an unrelated file. Reboot after applying the overlay.

### Step F: Load the driver

```bash
sudo insmod ./tmp102_learning.ko
sudo dmesg | grep -i tmp102
```

With a properly installed module, `sudo modprobe tmp102_learning` is preferred. Do not manually create a duplicate device with `new_device` when the overlay already declares it.

### Step G: Read temperature and configure threshold

```bash
./temp_app read
./temp_app get-limit
sudo ./temp_app set-limit 30000
./temp_app get-limit
```

Illustrative output for a read: `Temperature: 25.0000 C (25000 mC)`. Your actual sensor value will differ.

## 8. What happens inside `probe()`?

1. Device Tree says `compatible = "learning,tmp102-demo"` and `reg = <0x48>`.
2. I2C Core creates an `i2c_client` with `client->addr = 0x48` and `client->adapter` pointing to bus 1.
3. Linux finds the registered driver whose `of_match_table` contains the compatible string.
4. Linux calls `tmp102_probe(client, id)` (Linux 5.5 callback form).
5. `probe()` checks adapter support and tries a sensor register read.
6. If successful, `probe()` creates sysfs attributes and returns `0`.
7. Linux marks the device bound to the driver.

**The I2C Core passes `client` automatically.** Your driver does not manually allocate it in `probe()`.

## 9. Debugging table: problem, path, command, and action

| Problem | Path to inspect | Command | Meaning | Action to take |
|---|---|---|---|---|
| No `i2c-1` | `/sys/class/i2c-adapter/` | `ls /sys/class/i2c-adapter/` | Bus not registered | Enable controller in active Device Tree; check adapter driver and `dmesg`. |
| Bus exists, no `1-0048` | `/sys/bus/i2c/devices/` | `ls /sys/bus/i2c/devices/` | Client not created | Check overlay, `reg = <0x48>`, and correct bus. |
| Sensor Device Tree node missing | `/proc/device-tree/` | `find /proc/device-tree -name 'temperature-sensor@48'` | Overlay not applied | Install correct `.dtbo`, enable in active `config.txt`, reboot. |
| Driver not registered | `/sys/bus/i2c/drivers/` | `ls /sys/bus/i2c/drivers/` | Module not loaded/registered | Use `insmod` or `modprobe`; check logs. |
| Device exists but not bound | `/sys/bus/i2c/devices/1-0048/driver` | `readlink /sys/bus/i2c/devices/1-0048/driver` | Match or probe failed | Check `compatible`, `dmesg`, and probe return values. |
| Driver bound, no temperature file | `/sys/bus/i2c/devices/1-0048/` | `ls /sys/bus/i2c/devices/1-0048/` | Sysfs file not created | Check `DEVICE_ATTR_RO` and `sysfs_create_group()`. |
| Temperature read fails | `/sys/bus/i2c/devices/1-0048/temp_millicelsius` | `cat /sys/bus/i2c/devices/1-0048/temp_millicelsius` | Transfer or hardware problem | Check SDA/SCL, power, address, and `i2c_transfer()` errors. |
| Module format error | `/lib/modules/$(uname -r)/` | `uname -r; modinfo ./tmp102_learning.ko` | Module/kernel mismatch | Rebuild against matching kernel build tree/config. |
| Probe deferred | `/sys/kernel/debug/devices_deferred` | `cat /sys/kernel/debug/devices_deferred` | Dependency not ready | Identify and enable missing dependency. |
| Address already occupied | `/sys/bus/i2c/devices/1-0048/` | `readlink /sys/bus/i2c/devices/1-0048/driver` | Duplicate device or bound driver | Check current owner; do not double-register. |

### Why use `readlink`?

```bash
readlink /sys/bus/i2c/devices/1-0048/driver
```

If the result ends with `.../drivers/tmp102_learning`, your sensor is **bound** to this driver. If the `driver` link does not exist, the device is **not currently bound**. That can happen even when the `1-0048` device itself exists.

For the full absolute path:

```bash
readlink -f /sys/bus/i2c/devices/1-0048/driver
```

### Safe, read-only diagnostic sequence

```bash
uname -r
ls /sys/class/i2c-adapter/
ls /sys/bus/i2c/devices/
ls /sys/bus/i2c/drivers/
readlink /sys/bus/i2c/devices/1-0048/driver
ls -l /sys/bus/i2c/devices/1-0048/of_node
sudo dmesg | grep -iE 'tmp102|i2c|probe'
ls /sys/bus/i2c/devices/1-0048/
```

**Hardware warning:** `i2cdetect -y 1` can disturb certain I2C devices. Only scan when safe. `UU` usually means an address is claimed by a kernel driver, and a scan result does not prove the device is a TMP102.

## 10. Yocto integration: what changes?

Your Yocto BSP needs to:

1. Enable the Raspberry Pi I2C adapter driver and I2C Core in the kernel.
2. Package this out-of-tree kernel module with a kernel-module recipe (often `inherit module`).
3. Package the userspace `temp_app` executable with a separate application recipe.
4. Build the `.dtbo` and place it in the firmware boot partition's overlays directory.
5. Add `dtoverlay=tmp102-learning` to the active firmware `config.txt`.
6. Include both packages in the image and ensure the module loads at boot.

The exact `.bb` recipes and bootfile deployment depend on your `MACHINE`, meta-raspberrypi revision, and kernel provider. Avoid assuming the same paths for every Yocto image.

## 11. Important limitations

- This is a **teaching driver**. Production Linux systems should normally use the existing upstream TMP102 `hwmon` driver.
- It assumes normal 12-bit temperature mode (`EM=0`). If your device is configured for extended mode, conversion must be changed.
- Writing the high threshold alone does not fully configure ALERT output behavior.
- Do not bind the standard TMP102 driver and this example driver to the same device at the same time.
- The code needs to be built against your exact Linux 5.5 kernel and tested with real hardware; this guide does not claim hardware verification.

## 12. Final revision notes

- **Device Tree** describes *what is connected*.
- **I2C Core** creates the `i2c_client` and matches drivers.
- **`probe()`** receives the client, tests the sensor, and creates sysfs files.
- **Client driver** knows the TMP102 registers.
- **Adapter driver** knows the Raspberry Pi I2C controller hardware.
- **Application** reads/writes sysfs attributes; it does not directly manipulate controller registers.

## References

- [Linux 5.5 I2C client driver documentation](https://www.kernel.org/doc/html/v5.5/i2c/writing-clients.html)
- [Linux 5.5 I2C device instantiation](https://www.kernel.org/doc/html/v5.5/i2c/instantiating-devices.html)
- [Texas Instruments TMP102 datasheet](https://www.ti.com/lit/ds/symlink/tmp102.pdf)

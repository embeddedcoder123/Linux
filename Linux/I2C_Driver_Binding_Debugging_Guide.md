# Linux I2C Driver Binding Debugging: Beginner-Friendly Step-by-Step Guide

**Example hardware:** Raspberry Pi running Linux 5.5 with a TMP102 temperature sensor on I2C bus 1, address `0x48`.

**Goal:** Learn why an I2C sensor might be missing from `/sys/bus/i2c/devices/`, why `probe()` may not run, and exactly which commands to use to find the problem.

> **Important:** A sensor appearing in sysfs does **not** mean the sensor responded electrically. Linux can create an I2C device from Device Tree even if the physical sensor is disconnected. Device creation, driver matching, successful `probe()`, and working I2C communication are separate checks.

---

## 1. First understand the five stages

Imagine Linux is preparing to talk to a temperature sensor:

1. **I2C controller is enabled:** Raspberry Pi hardware has an I2C controller.
2. **Adapter driver registers a bus:** The Linux adapter driver (often `i2c-bcm2835`) makes a bus such as `i2c-1` available.
3. **Device Tree declares the sensor:** The I2C Core creates a software object called `i2c_client` for address `0x48`.
4. **Linux finds the matching client driver:** The Device Tree `compatible` string matches the driver's `of_match_table`.
5. **Linux calls `probe()`:** If `probe()` returns `0`, the device is successfully bound to the driver.

**Very simple memory trick:**

- **Bus exists?** Check the adapter.
- **Device exists?** Check Device Tree and device creation.
- **Driver exists?** Check module registration.
- **Bound?** Check matching and `probe()` result.
- **Temperature works?** Check I2C transfers and hardware.

---

## 2. What does `/sys/bus/i2c/` contain?

| Path | Simple meaning |
|---|---|
| `/sys/class/i2c-adapter/` | List of registered I2C buses |
| `/sys/bus/i2c/devices/` | List of I2C bus/device objects |
| `/sys/bus/i2c/devices/1-0048` | I2C client at bus 1, address `0x48` |
| `/sys/bus/i2c/drivers/` | List of registered I2C drivers |
| `/sys/bus/i2c/devices/1-0048/driver` | Link to the driver currently bound to this sensor |
| `/sys/bus/i2c/devices/1-0048/of_node` | Link to the sensor's Device Tree node, when available |

`1-0048` is **not** a temperature value. It means **bus number 1** and **I2C address 0x48**.

---

## 3. Step 1: Is the I2C bus registered?

Run:

```bash
ls /sys/class/i2c-adapter/
```

Example:

```text
i2c-1
```

**Meaning:** Linux registered bus 1. This is good, but it does not prove the sensor exists.

Also try:

```bash
i2cdetect -l
```

This needs the optional `i2c-tools` package.

### If `i2c-1` is missing

Check:

```bash
dmesg | grep -i i2c
lsmod | grep i2c_bcm2835
```

Possible causes:

- Controller disabled in the active Device Tree.
- Raspberry Pi I2C adapter driver unavailable or failed to initialize.
- Wrong controller or bus number assumed.

**Important:** An empty `lsmod` result does not prove a driver is missing. It may be built into the kernel.

On Raspberry Pi firmware-based boot setups, enabling I2C often uses:

```ini
dtparam=i2c_arm=on
```

in the active `config.txt`. Exact boot file paths depend on your image or Yocto BSP.

**Do not continue assuming bus 1 exists until this check passes.**

---

## 4. Step 2: Did Linux create the I2C device?

Run:

```bash
ls /sys/bus/i2c/devices/
```

Look for:

```text
1-0048
```

Or check directly:

```bash
ls -ld /sys/bus/i2c/devices/1-0048
```

### Case A: `1-0048` is missing

**Simple meaning:** Linux has not created the I2C client at bus 1, address `0x48`.

Likely causes:

1. Overlay not applied.
2. Overlay targets the wrong controller.
3. Sensor node disabled or absent from the active Device Tree.
4. Wrong bus number or address.

### Case B: `1-0048` exists

**Simple meaning:** Linux knows about a software I2C device at that address. Next check whether a driver is bound.

**Important:** The device node may exist even when the sensor is unplugged, because Device Tree describes expected hardware rather than discovering it automatically.

---

## 5. Step 3: Check your Device Tree overlay

Our example overlay describes a sensor at `0x48` on I2C1:

```dts
/dts-v1/;
/plugin/;

/ {
    compatible = "brcm,bcm2835";

    fragment@0 {
        target = <&i2c1>;
        __overlay__ {
            status = "okay";
            #address-cells = <1>;
            #size-cells = <0>;

            temperature-sensor@48 {
                /* Name Linux uses for Device Tree driver matching */
                compatible = "learning,tmp102-demo";

                /* 7-bit address of the sensor */
                reg = <0x48>;
                status = "okay";
            };
        };
    };
};
```

Compile with `dtc`:

```bash
dtc -@ -I dts -O dtb -o tmp102-demo.dtbo tmp102-demo-overlay.dts
```

For a Raspberry Pi firmware boot setup, place `.dtbo` in the **active** boot partition's overlay directory and add this to its `config.txt`:

```ini
dtparam=i2c_arm=on
dtoverlay=tmp102-demo
```

Reboot after changing the boot overlay.

### Is the sensor in the *active* Device Tree?

```bash
find /proc/device-tree -name 'temperature-sensor@48'
```

If it prints a path, inspect the compatible property using that actual path:

```bash
tr '\0' '\n' < /proc/device-tree/<ACTUAL_PATH>/compatible
```

**Replace `<ACTUAL_PATH>` with the actual path** from `find`; it is a placeholder, not a command to paste literally.

Expected string:

```text
learning,tmp102-demo
```

If the node is absent, fix the overlay application before debugging the client driver's `probe()`.

---

## 6. Step 4: Is your driver registered with Linux?

Run:

```bash
ls /sys/bus/i2c/drivers/
```

Look for:

```text
tmp102_demo
```

If missing, try loading the driver:

```bash
sudo insmod ./tmp102_demo.ko
```

Or, if it is installed in the correct kernel module directory:

```bash
sudo modprobe tmp102_demo
```

Then check:

```bash
dmesg | tail -n 30
ls /sys/bus/i2c/drivers/tmp102_demo/
```

### Why might loading fail?

- Module was built for a different kernel.
- Module dependencies are missing.
- Driver initialization failed.
- Driver source has a build or registration problem.

Useful checks:

```bash
uname -r
modinfo ./tmp102_demo.ko
```

Compare the module's `vermagic` with your running kernel and its configuration.

---

## 7. Step 5: Is the sensor actually bound to the driver?

Run:

```bash
readlink /sys/bus/i2c/devices/1-0048/driver
```

### If you see something like:

```text
../../../bus/i2c/drivers/tmp102_demo
```

**Good:** The device is bound to your driver. Its `probe()` succeeded.

### If the `driver` link is missing

The device exists but no driver is bound. Investigate:

- Driver not registered.
- Driver matching failed.
- `probe()` returned an error.
- `probe()` was deferred.

If another driver appears instead, it already owns this client. Do not bind two drivers to the same I2C client simultaneously.

---

## 8. Step 6: Why might matching fail?

Device Tree says:

```dts
compatible = "learning,tmp102-demo";
```

Your kernel driver should contain:

```c
/* The Device Tree-compatible string must match exactly. */
static const struct of_device_id tmp102_demo_of_match[] = {
    { .compatible = "learning,tmp102-demo" },
    { } /* Marks end of table */
};
MODULE_DEVICE_TABLE(of, tmp102_demo_of_match);

static struct i2c_driver tmp102_demo_driver = {
    .driver = {
        .name = "tmp102_demo",
        .of_match_table = tmp102_demo_of_match,
    },
    .probe = tmp102_demo_probe,
};
```

**Key point:** `compatible` is for matching. `.name` is the Linux driver name; it does not need to be the same text as `compatible`.

A separate `i2c_device_id` table can support traditional name-based matching, but **both matching tables do not have to match** for `probe()` to run.

`MODULE_DEVICE_TABLE()` helps module-loading tools discover which module supports the device. It does not directly call `probe()`.

---

## 9. Step 7: Add debugging messages to `probe()`

This is a **diagnostic example** for Linux 5.5. It assumes your project already defines `tmp102_read_reg()` to read two bytes from a sensor register.

```c
static int tmp102_demo_probe(struct i2c_client *client,
                             const struct i2c_device_id *id)
{
    u16 raw;
    int ret;

    /* First message: proves Linux entered probe(). */
    dev_info(&client->dev, "TMP102 probe started\n");

    /* The client tells us which bus and address to use. */
    dev_info(&client->dev, "I2C bus: %d\n", client->adapter->nr);
    dev_info(&client->dev, "I2C address: 0x%02x\n", client->addr);

    /* Check that the adapter supports ordinary I2C transfers. */
    if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C)) {
        dev_err(&client->dev, "Adapter does not support I2C transfers\n");
        return -EOPNOTSUPP;
    }

    /* Register 0x00 holds the TMP102 temperature measurement. */
    ret = tmp102_read_reg(client, 0x00, &raw);
    if (ret) {
        dev_err(&client->dev, "Temperature register read failed: %d\n", ret);
        return ret;
    }

    dev_info(&client->dev, "Raw register: 0x%04x\n", raw);

    /* In the full project, create the sysfs attributes here. */
    /* Return 0 only after all required initialization succeeds. */
    dev_info(&client->dev, "TMP102 probe successful\n");
    return 0;
}
```

**Do not replace your full production `probe()` with this abbreviated example without keeping its sysfs creation and cleanup.**

Read logs:

```bash
sudo dmesg | grep -i tmp102
```

### How to interpret the output

| What you see | Simple explanation |
|---|---|
| No `probe started` | Linux may not have called your probe; check matching and module registration. |
| `probe started` | Driver matching and probe invocation happened. |
| `Adapter does not support` | Wrong or limited adapter capability. |
| `read failed` | Bus transaction failed; check wiring, address, and hardware. |
| `probe successful` | This diagnostic probe completed successfully. |

**Note:** Even if `probe()` succeeds, a later temperature read may still fail. Debug each operation separately.

---

## 10. Step 8: Check hardware carefully

If the sensor exists in sysfs but an actual read fails, inspect the physical connections:

| TMP102 breakout | Raspberry Pi header |
|---|---|
| VCC | 3.3 V, pin 1 |
| GND | Ground, pin 6 |
| SDA | GPIO2 / SDA1, pin 3 |
| SCL | GPIO3 / SCL1, pin 5 |
| ADD0 | Ground for `0x48` |

Confirm the breakout's actual pinout and pull-ups. **Do not connect 5 V I2C logic directly to Raspberry Pi GPIO.**

For a bus that is safe to scan, you can use:

```bash
sudo i2cdetect -y 1
```

Interpretation:

- `48`: Something acknowledged at address `0x48` during the scan.
- `UU`: The address is occupied by a kernel driver.
- `--`: No device acknowledged that scan method.

**Caution:** Scanning can disturb certain I2C devices. A response does not prove the chip is a TMP102, and no response is not conclusive proof of a hardware fault. Avoid scanning a bus with sensitive devices.

---

## 11. Step 9: Check deferred probing

A driver can ask Linux to try again later if a required dependency is not ready.

If debugfs is available:

```bash
sudo mount -t debugfs debugfs /sys/kernel/debug
cat /sys/kernel/debug/devices_deferred
```

If your sensor is listed, check which dependency is missing. On older kernels, the available details can be limited.

---

## 12. Step 10: What if the driver binds but the temperature file is missing?

Suppose this works:

```bash
readlink /sys/bus/i2c/devices/1-0048/driver
```

But this fails:

```bash
cat /sys/bus/i2c/devices/1-0048/temp_millicelsius
```

**Simple meaning:** The driver is bound, but your custom sysfs attribute may not have been created.

In our full TMP102 project, `probe()` needs to call:

```c
ret = sysfs_create_group(&client->dev.kobj, &tmp102_demo_group);
if (ret)
    return ret;
```

Check the attribute definition and registration, then inspect `dmesg` for any errors. If `cat` finds the file but returns an I/O error, debug the register-read callback instead.

---

## 13 Linux I2C Driver Debugging and Troubleshooting

| Problem / Observation | Linux Path to Check | Debugging Command | Possible Cause | Action to Take |
|---|---|---|---|---|
| I2C bus `i2c-1` missing | `/sys/class/i2c-adapter/` | `ls /sys/class/i2c-adapter/` | I2C controller disabled or adapter driver missing | Enable I2C using `dtparam=i2c_arm=on` in the active Raspberry Pi boot config. Check adapter driver and reboot. |
| I2C bus exists but sensor `1-0048` missing | `/sys/bus/i2c/devices/` | `ls /sys/bus/i2c/devices/` | Device Tree overlay not loaded or incorrect bus/address | Verify overlay, `reg = <0x48>`, and controller. Reboot after correcting the overlay. |
| Device Tree sensor node missing | `/proc/device-tree/` | `find /proc/device-tree -name 'temperature-sensor@48'` | Overlay not applied or incorrect | Recompile `.dts` to `.dtbo`, install in the correct boot overlay directory, enable in `config.txt`, and reboot. |
| Driver not registered | `/sys/bus/i2c/drivers/` | `ls /sys/bus/i2c/drivers/` | Kernel module not loaded | Run `sudo modprobe tmp102_demo` or `sudo insmod ./tmp102_demo.ko`. Check `dmesg` for errors. |
| Device exists but driver not bound | `/sys/bus/i2c/devices/1-0048/driver` | `readlink /sys/bus/i2c/devices/1-0048/driver` | Device Tree matching failed or `probe()` returned an error | Compare `compatible` strings, inspect kernel logs, and fix the failing initialization step. |
| `probe()` not called | `/sys/bus/i2c/drivers/tmp102_demo/` | `dmesg \| grep -i tmp102` | Driver not registered or matching failed | Add `dev_info()` at the beginning of `probe()`. Verify `.of_match_table` and module registration. |
| `probe()` called but fails | Kernel logs | `dmesg \| grep -i tmp102` | I2C transaction or initialization failure | Add error logs, check return values, and fix the failing operation. |
| Driver bound but temperature file missing | `/sys/bus/i2c/devices/1-0048/` | `ls /sys/bus/i2c/devices/1-0048/` | Sysfs attribute not created | Check `DEVICE_ATTR_RO()` and `sysfs_create_group()` in the driver. |
| Temperature file exists but read fails | `/sys/bus/i2c/devices/1-0048/temp_millicelsius` | `cat /sys/bus/i2c/devices/1-0048/temp_millicelsius` | I2C transfer or hardware failure | Check `i2c_transfer()` return value, SDA/SCL, power, address, and pull-up resistors. |
| `insmod` reports invalid module format | `/lib/modules/$(uname -r)/` | `uname -r` and `modinfo ./tmp102_demo.ko` | Module built for incompatible kernel | Rebuild using the exact running kernel's build tree and configuration. Check `vermagic`. |
| I2C address already in use | `/sys/bus/i2c/devices/1-0048/` | `readlink /sys/bus/i2c/devices/1-0048/driver` | Device already registered or bound | Check existing Device Tree registration and driver ownership. Avoid duplicate registration. |
| Probe deferred | `/sys/kernel/debug/devices_deferred` | `cat /sys/kernel/debug/devices_deferred` | Required dependency unavailable | Identify missing dependency, enable its driver or Device Tree node, and allow probing to retry. |
| I2C sensor not responding | `/dev/i2c-1` | `sudo i2cdetect -y 1` | Wrong address, wiring, power, or pull-ups | Verify SDA, SCL, 3.3V, GND, ADD0, and pull-ups. Scan only when safe for connected devices. |
---

## 14. Copy-paste read-only diagnostic commands

Run these commands first; they do not change the device binding:

```bash
# A. What kernel are we running?
uname -r

# B. Which I2C buses exist?
ls /sys/class/i2c-adapter/

# C. Did Linux create our sensor object?
ls /sys/bus/i2c/devices/

# D. Is our driver registered?
ls /sys/bus/i2c/drivers/

# E. Is the sensor bound to a driver?
readlink /sys/bus/i2c/devices/1-0048/driver

# F. Does the sensor have a Device Tree node?
ls -l /sys/bus/i2c/devices/1-0048/of_node

# G. What do the logs say?
sudo dmesg | grep -iE 'tmp102|i2c|probe'

# H. Does our custom sysfs attribute exist?
ls -l /sys/bus/i2c/devices/1-0048/temp_millicelsius
```

**How to use the output:** Stop at the first missing stage. Fix that stage before checking later stages. This is faster than changing driver code blindly.

---

## 15. Quick practice scenarios

### Scenario A: `i2c-1` exists, but `1-0048` does not

**Likely area:** Device Tree overlay or client creation. Inspect the active sensor node and bus/address. Don't debug `probe()` yet.

### Scenario B: `1-0048` exists, but no `driver` link

**Likely area:** Driver not loaded, matching failure, or probe failure. Check registered drivers, `compatible`, and `dmesg`.

### Scenario C: Driver link exists, but temperature read fails

**Likely area:** I2C register transaction or sysfs read callback. Inspect logs, wiring, address, and `tmp102_read_reg()`.

---

## 16. Final takeaway

**Remember these three checks:**

1. **Device created?** `/sys/bus/i2c/devices/1-0048`
2. **Driver registered?** `/sys/bus/i2c/drivers/tmp102_demo`
3. **Driver bound?** `/sys/bus/i2c/devices/1-0048/driver`

If all three are correct, next verify that the sysfs temperature attribute exists and that the physical sensor responds to real I2C transfers.

### References

- [Linux 5.5: How to instantiate I2C devices](https://www.kernel.org/doc/html/v5.5/i2c/instantiating-devices.html)
- [Linux 5.5: Writing I2C client drivers](https://www.kernel.org/doc/html/v5.5/i2c/writing-clients.html)

*All command outputs shown here are examples, not results from your Raspberry Pi.*

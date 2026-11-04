# MCP25xxFD CAN Driver — Code Walkthrough & Interview Debugging Guide

> Scope: the uploaded `mpc25xxfd_can_driver` ZIP. This source is a Linux SPI driver for the Microchip MCP2517FD-family CAN-FD controller. The code is largely an initialization/power-management and low-level SPI command driver; it is **not yet a complete SocketCAN transmit/receive network driver**. The CAN source itself says it currently uses the CAN block mainly to enter deep sleep.

## 1. Big picture

The Linux host (Raspberry Pi, for example) talks to the MCP2517FD over SPI. The controller has its own CAN/CAN-FD protocol engine, SRAM/FIFOs, oscillator/PLL, and an interrupt output.

Typical control path:

1. Device Tree / SPI core matches `microchip,mcp2517fd`.
2. SPI core calls the driver's `probe()`.
3. Driver allocates `struct mcp25xxfd_priv` and stores it as SPI driver data.
4. Clock configuration and SPI bus setup happen.
5. Optional regulator powers the chip.
6. Driver probes oscillator and starts controller clock.
7. CAN block is sanity-checked (register read + mode changes).
8. Debugfs is set up; interrupts are disabled; SRAM ECC is enabled and SRAM initialized.
9. CAN clock is stopped; device is left in a low-power state.
10. On remove/suspend, clocks, debugfs and power are cleaned up.

Conceptual diagram:

```text
Device Tree / SPI core
        |
        v
mcp25xxfd_base_probe()       [lifecycle/orchestration]
  |-- mcp25xxfd_clock_init() [clock rate, PLL/divider, SPI speeds]
  |-- spi_setup()
  |-- regulator enable
  |-- mcp25xxfd_clock_probe()
  |-- mcp25xxfd_clock_start()
  |-- mcp25xxfd_can_probe() [register sanity + mode-switch test]
  |-- debugfs setup
  |-- interrupt disable
  |-- mcp25xxfd_ecc_enable() [enable ECC + zero SRAM]
  |-- mcp25xxfd_clock_stop()
        |
        v
Low-level command helpers (mpc25xxfd_cmd.c)
  command/address bytes -> SPI transfer -> return status/data
```

## 2. Key files and responsibilities

| File | Responsibility |
|---|---|
| `mcp25xxfd_base.c` | SPI driver registration, probe/remove, regulator and PM |
| `mcp25xxfd_priv.h` | Per-device state shared among source files |
| `mpc25xxfd_cmd.c` / `mcp25xxfd_cmd.h` | SPI command framing, register/memory reads and writes, endian handling |
| `mcp25xxfd_clock.c` / `.h` | Oscillator readiness, PLL, controller clock-user management and SPI speed selection |
| `mcp25xxfd_can.c` / `.h` | CAN controller mode read/switch and identification/sanity tests |
| `mpc25xxfd_ecc.c` / `mcp25xxfd_ecc.h` | SRAM ECC enable, SRAM initialization, ECC error handling |
| `mpc25xxfd_crc.c` / `mcp25xx_crc.h` | CRC error interrupt controls |
| `mcp25xxfd_debugfs.c` / `.h` | Debugfs register dump/setup |
| `mcp25xxfd_regs.h` | Register addresses, bit masks, shifts, constants |
| `mcp25xxfd_int.h` | Interrupt helper declarations (implementation is not included in this ZIP) |

Notice: `mcp25xxfd_int.h` declares `mcp25xxfd_int_clear()` and `mcp25xxfd_int_enable()`, but their implementation is not in the ZIP. Likewise, this archive doesn't contain a complete CAN network interface path (SocketCAN `ndo_start_xmit`, RX IRQ/NAPI, FIFO configuration). Treat it as a partial driver/source snapshot.

## 3. `struct mcp25xxfd_priv`: the driver's state

This structure is allocated once per SPI device with `devm_kzalloc()`.

- `spi`: SPI device object; gives access to device, IRQ, SPI bus settings.
- `clk`: Linux clock handle for external/reference clock.
- `model`: model enum, here MCP2517FD (`0x2517`).
- `device_name`: formatted identifier used for logs/debugfs.
- `clock_freq`, `config`: input/effective clock, PLL, divider and clock-output settings.
- `clk_user_lock`, `clk_user_mask`, `clk_sleep_mask`: mutex and bitmasks to coordinate clock users and suspend/resume.
- `power`: optional regulator handle.
- `spi_setup_speed_hz`, `spi_normal_speed_hz`, `spi_use_speed_hz`: conservative probe SPI speed, regular speed, and currently selected speed.
- `spi_rxtx_lock`, `spi_tx[]`, `spi_rx[]`: reusable transfer buffers and lock.
- `regs`: cached OSC, IOCON, CRC and ECCCON register values.
- debugfs pointers: debug-only directory handles.

Interview point: per-device state is not global, so multiple instances can be supported. `devm_*` resources are automatically released when device detaches; explicit hardware shutdown is still needed.

## 4. Probe lifecycle — `mcp25xxfd_base_probe()`

### A. Match and validate IRQ
The `of_match_table` matches `"microchip,mcp2517fd"` and maps to model ID. Probe rejects `spi->irq <= 0`.

Debug:
- Check Device Tree node is enabled and compatible string matches.
- Verify the interrupt pin wiring, polarity/trigger flags, and Linux IRQ mapping.
- `dmesg | grep -i mcp25`
- Check `/proc/interrupts` once IRQ handling is actually enabled.

### B. Allocate private state
`devm_kzalloc()` zero-allocates the private object. `spi_set_drvdata()` attaches it to the SPI device; later helper functions retrieve it with `spi_get_drvdata()`.

Debug:
- If allocation fails, return `-ENOMEM`.
- Confirm `priv->spi` is assigned before helper calls.
- Avoid using `priv` after probe failure/resource teardown.

### C. Initialize clock configuration
`mcp25xxfd_clock_init()` parses optional DT properties, obtains the clock (`devm_clk_get`), validates rate, enables it, chooses PLL if input is <= configured threshold, calculates effective clock, then derives SPI speeds.

Debug:
- Inspect clock provider and `clock-frequency`/clock framework setup.
- Log `freq`, `clock_freq`, `spi_setup_speed_hz`, `spi_normal_speed_hz`.
- If rates are wrong, the oscillator-ready checks and SPI reads may fail.
- Check DT properties `microchip,clock-div2` and `microchip,clock-out-div` for valid values.

### D. Configure SPI
Sets `bits_per_word = 8`, then calls `spi_setup()`.

Debug:
- Validate SPI mode (CPOL/CPHA) against the controller datasheet/DT.
- Confirm chip select and MOSI/MISO/SCLK wiring.
- Start with low SPI speed; increase only after stable register reads.
- `spi_setup()` errors should be propagated; inspect `ret`.

### E. Optional power regulator
`devm_regulator_get_optional(..., "vdd")` obtains supply. `-EPROBE_DEFER` is propagated; optional missing regulator is treated as no-op by `mcp25xxfd_base_power_enable()`.

Debug:
- Check regulator voltage and enable state.
- Confirm supply name in Device Tree is `vdd-supply`.
- Do not confuse “optional regulator absent” with power physically being present.

### F. Probe oscillator, start clock, probe CAN block
`mcp25xxfd_clock_probe()` validates OSC register state; `mcp25xxfd_clock_start()` enables the CAN clock user. Then `mcp25xxfd_can_probe()` checks TXQCON and CAN_CON mode.

Debug:
- If OSC reads `0x00000000` or `0xffffffff`, suspect SPI wiring, CS, power, wrong mode/speed, or wrong device.
- If OSC indicates PLL enabled but not ready, check reference clock and PLL config.
- If TXQCON.TXEN is unexpectedly clear, reduce SPI speed and inspect signal quality.
- Check CAN_CON mode and compare with expected Configuration mode after reset.

### G. Debugfs, interrupts and ECC
Debugfs registers are exposed; interrupts are disabled for setup. ECC is enabled and SRAM is cleared in 256-byte chunks. The CAN clock is then stopped.

Debug:
- Check whether debugfs is mounted: `mount | grep debugfs`.
- Inspect `/sys/kernel/debug/` and the driver's directory, if configured.
- ECC SRAM initialization failures: log each SRAM offset and SPI return value; verify SRAM address macro and transfer length.
- Ensure interrupts are disabled before manipulating initialization registers.

### H. Error labels / cleanup
The `goto` labels unwind in reverse order: debugfs remove -> stop controller clock -> disable power -> release external clock. This is a classic kernel pattern to avoid resource leaks.

Interview point: each failure branch must unwind only resources already acquired. Review labels in order and identify which successful operation each cleanup reverses.

## 5. SPI command layer (`mpc25xxfd_cmd.c`)

### Command framing
`mcp25xxfd_cmd_calc(cmd, addr, data)` combines the instruction and 12-bit register address and emits two bytes, MSB first. Commands include:
- RESET `0x0000`
- WRITE `0x2000`
- READ `0x3000`
- CRC variants and write-save (defined in header)

For example, read register at address `A` means send READ instruction + address bytes, then clock out the register data.

### Transfer wrappers
- `mcp25xxfd_cmd_sync_transfer()` applies `priv->spi_use_speed_hz` to every transfer and calls `spi_sync_transfer()`.
- `mcp25xxfd_cmd_sync_write()` wraps one TX transfer.
- `mcp25xxfd_cmd_write_then_read()` prepares TX/RX buffers and performs a combined transfer (or two transfers for half-duplex).
- `mcp25xxfd_cmd_write_then_write()` concatenates command and payload in one TX buffer.

Debug:
1. Log command bytes, address, length, SPI speed and return code (use `dev_dbg`, not noisy `printk`).
2. If transfer returns nonzero, don't interpret RX bytes as valid.
3. Use a logic analyzer to confirm command bytes, CS continuity, clock polarity/phase, number of clock cycles, and returned bytes.
4. Test a known, stable register repeatedly before testing RAM/bulk operations.

### Buffer management
The code tries to use reusable `priv->spi_tx` and `priv->spi_rx` buffers protected by `spi_rxtx_lock`; larger or contended transfers allocate heap memory. It copies caller buffers to heap-backed transfer memory, avoiding DMA/stack lifetime issues.

Debug:
- Watch for allocation failure `-ENOMEM`.
- Ensure lock is released on every path.
- Check TX/RX buffer sizes against controller SRAM buffer sizes and SPI maximum transfer limits.
- Use kernel memory debugging/KASAN if corruption is suspected.

### Register helpers and masks
- `readn/writen`: raw bytes at address.
- `read_mask/write_mask`: transfer only the byte span touched by a mask.
- `read_regs/write_regs`: multiple 32-bit registers and endian conversion.
- `read()/write()`: inline full 32-bit mask wrappers.
- `reset()`: allocate command buffer, send RESET, free it.

Mask example: mask `0x00ff0000` means only byte 2 of a 32-bit register is needed; helper calculates first/last byte and reads/writes that slice.

Debug:
- Verify mask is nonzero.
- Verify register address + byte offset is correct.
- For endian bugs, compare raw SPI bytes against CPU-side value after `le32_to_cpu` / `cpu_to_le32`.
- A common trap in this source: review `bytes / sizeof(bytes)` in `read_regs()` and `write_regs()` carefully. `sizeof(bytes)` is the size of the `u32 bytes` parameter (typically 4), not the size of one register; it happens to compute bytes/4, but spelling `sizeof(u32)` is clearer and less error-prone.

## 6. CAN mode logic (`mcp25xxfd_can.c`)

### `mcp25xxfd_can_get_mode()`
Reads `CAN_CON`, extracts `OPMOD` using mask and shift, and returns current mode (or negative SPI error).

### `mcp25xxfd_can_switch_mode()`
1. Read current CAN_CON when a register pointer is supplied; otherwise use local dummy for initialization/sleep.
2. Clear `REQOP` and `OPMOD` fields.
3. Insert requested mode into request field and cached effective-mode field.
4. For Sleep, fake OSC status because oscillator shuts off and chip stops responding.
5. Write CAN_CON.
6. Sleep returns immediately; non-sleep modes poll up to 256 iterations until `OPMOD` matches.
7. Timeout returns `-ETIMEDOUT`.

Debug:
- Log requested mode, register before/after, each observed OPMOD (rate-limited).
- Confirm REQOP is written correctly and OPMOD is hardware-updated (don't assume write alone proves transition).
- A timeout can be caused by CAN bus activity, clock issue, incorrect mode value, or SPI failures.
- Do not poll SPI after Sleep because controller intentionally stops responding.

### `mcp25xxfd_can_probe()`
1. Read TXQCON and verify TXEN.
2. Read current CAN mode.
3. If already Configuration mode, test switch to Internal Loopback and back to Configuration.
4. If mode is unexpected but register is nonzero, attempt Configuration mode and then run the same mode-switch test.
5. If register reads zero or mode switch fails, return an error.

Interview framing: this is a “device identity + basic functional test” rather than CAN traffic test. Loopback mode validates controller mode-control path but does not validate external CAN transceiver, termination, CANH/CANL or real bus communication.

## 7. Clock logic (`mcp25xxfd_clock.c`)

Clock code manages two concepts:
- external/reference clock provided to the chip;
- logical users that require the CAN controller clock.

The user mask + mutex avoid stopping a clock while another subsystem still needs it. Probe checks oscillator readiness and may retry once. `clock_init()` calculates effective frequency and SPI rates. `clock_fake_sleep()` changes cached OSC bits to represent sleep when hardware is no longer readable.

Debug:
- Print requested user bitmask, old/new mask, OSC register, PLLEN/PLLRDY/OSCRDY/SCLKRDY.
- Verify external oscillator physically present with scope.
- Ensure lock protects shared mask state.
- Test start/stop balance (every start user should be paired with stop).
- If SPI works at setup but fails at normal speed, lower normal speed: likely clock or signal integrity issue.

## 8. ECC and CRC

### ECC (`mpc25xxfd_ecc.c`)
- `ecc_enable_int()` enables ECC and optionally single/double error interrupt bits.
- `ecc_enable()` enables ECC with interrupts off, then writes zeros across controller SRAM in 256-byte chunks so ECC bits are initialized.
- `ecc_clear_int()` reads ECCSTAT, logs error type/address (single or double), then clears flags.

Debug:
- Record failing SRAM address and transfer offset.
- Check that address range and chunk size stay inside SRAM.
- A double-bit ECC event is more serious than a single-bit event.
- Confirm ECC enable precedes SRAM accesses.

### CRC (`mpc25xxfd_crc.c`)
Manipulates CRC error and format-error interrupt enable bits in cached CRC register; clear function writes the interrupt flags with the relevant mask.

Debug:
- Distinguish CRC mismatch from SPI physical failure.
- Compare expected CRC protocol framing and payload length.
- Clear status flags only after recording them.

## 9. Debugfs (`mcp25xxfd_debugfs.c`)
Creates debug entries to dump register ranges and CAN register sets. Use it for inspection, not as a substitute for checking SPI electrical signals.

Debug:
- First verify debugfs mount and CONFIG_DEBUG_FS.
- Dump registers before and after mode/clock operations.
- Avoid writing arbitrary registers from debugfs on live hardware; this can put the controller into an invalid state.

## 10. Step-by-step practical debugging workflow

### Step 0 — Validate hardware before driver
- Check VDD and ground.
- Scope external oscillator/clock.
- Check SPI SCLK/MOSI/MISO/CS and IRQ line.
- Confirm transceiver power and CAN termination separately.
- Use a logic analyzer: CS should frame command + data correctly.

### Step 1 — Confirm driver bind
```sh
dmesg -w
ls -l /sys/bus/spi/devices/
ls /sys/bus/spi/drivers/
```
Look for probe messages and exact error code. Device Tree compatible and `reg`/SPI CS must match.

### Step 2 — Start with low SPI frequency
Set conservative SPI frequency first. If register values stabilize, increase gradually. Compare the known register repeatedly. Values alternating between plausible and `0x00000000`/`0xffffffff` point toward physical/protocol instability.

### Step 3 — Follow probe in order
Add `dev_dbg()` at each stage and enable dynamic debug where available:
```sh
# Example (module/source path must match your kernel build)
echo 'file mcp25xxfd*.c +p' > /sys/kernel/debug/dynamic_debug/control
```
Record function, register, requested mode, return code, and clock rate. Use `dev_err()` for failures and `dev_dbg()` for detailed traces.

### Step 4 — Validate SPI framing
- Command bytes should be correct for READ/WRITE and target address.
- Verify byte order.
- Verify transfer length.
- Verify whether SPI controller is full or half duplex.
- Confirm RX starts at the expected byte offset.
- Check return value from every `spi_sync_transfer()`.

### Step 5 — Validate clock and mode
Read OSC, CAN_CON, TXQCON. Verify oscillator ready, PLL ready if enabled, and expected configuration mode. Attempt internal loopback -> configuration transition and verify OPMOD by reading hardware.

### Step 6 — Validate SRAM/ECC
Enable ECC, initialize RAM. If failure occurs, log each chunk's offset and length. Verify 2KB SRAM bounds and register-address macro.

### Step 7 — Validate external CAN network (not covered fully by this ZIP)
To test actual CAN frames, a complete SocketCAN implementation and transceiver are needed. Check:
```sh
ip link show
ip -details link show can0
ip link set can0 up type can bitrate 500000
candump can0
cansend can0 123#11223344
```
These commands apply only after a network interface named `can0` is registered by a complete driver and the physical bus is wired/terminated. This ZIP's source does not itself implement all those pieces.

## 11. Interview questions and concise answer cues

**Q: What is probe?**  
A: SPI driver's initialization callback after device matching. It allocates state, configures resources, verifies hardware, and leaves device in a defined state.

**Q: Why `devm_kzalloc`?**  
A: Device-managed zeroed allocation; memory is released automatically when the device detaches.

**Q: Why `spi_set_drvdata` / `spi_get_drvdata`?**  
A: Store and retrieve per-device private context from SPI device.

**Q: Why mutex around SPI buffers?**  
A: The reusable TX/RX buffers are shared by concurrent call paths; lock prevents simultaneous reuse/corruption.

**Q: Why check SPI return values?**  
A: Failed transfer means received data is not trustworthy; propagate error rather than acting on garbage.

**Q: Why little-endian conversion?**  
A: Controller register representation is little-endian; CPU native endian may differ.

**Q: Why read-modify-write with a mask?**  
A: Update selected fields without overwriting unrelated register bits.

**Q: Why use loopback during probe?**  
A: Sanity-test internal mode switching without relying on an external CAN bus.

**Q: What does ECC initialization do?**  
A: Enables SRAM error checking and writes known data across SRAM so ECC parity is initialized before reads.

**Q: How would you debug “SPI read always 0xff”?**  
A: Verify power, CS, MISO, SPI mode, clock, command bytes, address, wiring and scope traces; lower SPI speed; inspect transfer return status.

**Q: How would you debug mode-switch timeout?**  
A: Read CAN_CON before/after, log REQOP/OPMOD, confirm OSC/PLL readiness, check SPI errors and bus activity, then verify datasheet timing.

**Q: Is this a complete CAN driver?**  
A: No. The archive focuses on controller bring-up, clock/power, SPI commands, mode sanity, ECC/CRC and debugfs. It lacks the complete SocketCAN TX/RX path in this snapshot.

## 12. Recommended code reading order

1. `mcp25xxfd_priv.h` — understand state and shared data.
2. `mcp25xxfd_base.c` — follow probe and cleanup.
3. `mcp25xxfd_cmd.h` then `mpc25xxfd_cmd.c` — understand SPI wire protocol.
4. `mcp25xxfd_regs.h` — look up each register and field.
5. `mcp25xxfd_clock.c` — clock/PLL and speed decisions.
6. `mcp25xxfd_can.c` — CAN mode logic and probe test.
7. `mpc25xxfd_ecc.c`, `mpc25xxfd_crc.c`, debugfs.

For each function, ask: **inputs → hardware side effect → return value → failure cleanup → how can I observe it?** This is a strong interview/debugging habit.

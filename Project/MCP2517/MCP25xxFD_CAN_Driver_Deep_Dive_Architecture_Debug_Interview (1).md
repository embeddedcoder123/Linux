# MCP25xxFD Linux SPI Driver — Deep Dive, Architecture, Debugging & Interview Guide

## Reading guide and scope

This guide is based on the uploaded 2019 source archive `mpc25xxfd_can_driver-master`. It is a **bring-up / clock-power / low-level SPI command source snapshot**, not a complete production SocketCAN network driver.

The source includes:
- SPI driver binding and probe/remove/PM (`mcp25xxfd_base.c`)
- per-device state (`mcp25xxfd_priv.h`)
- SPI command framing and register access (`mpc25xxfd_cmd.c`, `mcp25xxfd_cmd.h`)
- clock and oscillator logic (`mcp25xxfd_clock.c`)
- CAN controller mode sanity tests (`mcp25xxfd_can.c`)
- ECC and CRC helpers
- debugfs register access

It does **not** include the complete CAN networking path (network-device registration, `ndo_start_xmit`, RX interrupt/NAPI, FIFO configuration, SocketCAN error reporting). The header `mcp25xxfd_int.h` declares interrupt helpers but their implementation is not in this archive. So don't claim that this archive alone creates `can0` and transfers CAN frames.

---

# 1. System architecture: hardware + Linux

## 1.1 Hardware data path

```text
Linux CPU (Raspberry Pi / embedded host)
   |
   | SPI controller: SCLK, MOSI, MISO, CS
   v
MCP2517FD CAN-FD controller
   |-- oscillator / PLL / controller clock
   |-- CAN protocol engine
   |-- 2 KB SRAM (message FIFOs / queues)
   |-- register bank
   |-- ECC logic for SRAM
   |-- interrupt output (IRQ)
   |
   v
CAN transceiver (external physical-layer IC)
   |-- converts controller logic TX/RX to differential CANH/CANL
   v
CAN bus (termination, other nodes)
```

SPI and CAN are different links:
- **SPI** is the host-to-controller management/data interface.
- **CAN/CAN-FD** is the controller-to-network protocol interface.
- The MCP2517FD controller is not itself the CANH/CANL transceiver.
- An internal loopback mode sanity test does not prove the external transceiver, wiring, termination or bus is good.

## 1.2 Linux driver layers

```text
Device Tree node / SPI board enumeration
                 |
                 v
              SPI Core
      compatible/id-table matching
                 |
                 v
   mcp25xxfd_can_driver.probe()
                 |
                 v
      mcp25xxfd_base_probe()
      (resource orchestration)
       |       |        |
       |       |        +--> regulator / power
       |       +------------> clock helpers
       +--------------------> command helpers
                                 |
                                 v
                           SPI controller
                                 |
                                 v
                          MCP2517FD registers
```

A function call into `mcp25xxfd_cmd_read()` eventually results in an SPI transfer. The helper layers do not directly access a CPU memory-mapped register window: the chip is an SPI peripheral.

## 1.3 Probe sequence in exact conceptual order

```mermaid
flowchart TD
  A["SPI core matches microchip,mcp2517fd"] --> B["base_probe: validate spi->irq > 0"]
  B --> C["devm_kzalloc priv"]
  C --> D["spi_set_drvdata; priv->spi; model/name; mutex"]
  D --> E["clock_init: parse DT, clock rate, PLL/dividers, SPI speeds"]
  E --> F["spi_setup: 8 bits per word"]
  F --> G["get optional vdd regulator and enable"]
  G --> H["clock_probe: oscillator / initial controller checks"]
  H --> I["clock_start: add CAN clock user"]
  I --> J["can_probe: TXQCON check, read mode, test loopback/config"]
  J --> K["debugfs_setup"]
  K --> L["int_enable(false)"]
  L --> M["ecc_enable: ECC on + initialize SRAM"]
  M --> N["clock_stop: remove CAN clock user"]
  N --> O["probe succeeds; controller left low power"]
```

Important: actual `clock_probe()` may itself manipulate/start clocks; follow its implementation when tracing exact runtime behavior. `base_probe()` is the orchestration layer and should be read alongside `clock.c`.

---

# 2. File-by-file map

| File | What it owns | Interview description |
|---|---|---|
| `mcp25xxfd_base.c` | SPI driver registration, probe/remove, suspend/resume, regulator | Lifecycle and resource orchestration |
| `mcp25xxfd_priv.h` | `struct mcp25xxfd_priv` | Per-device context shared by helpers |
| `mcp25xxfd_cmd.h` | SPI instructions and helper declarations | Command API / protocol definitions |
| `mpc25xxfd_cmd.c` | command bytes, SPI transfers, register and memory helpers | Low-level transport and endian conversion |
| `mcp25xxfd_regs.h` | register offsets and bit definitions | Datasheet register map |
| `mcp25xxfd_clock.c/.h` | clock configuration, oscillator ready, logical clock users | Clock lifecycle and concurrency |
| `mcp25xxfd_can.c/.h` | read/switch CAN operation mode, probe sanity check | Controller-mode validation |
| `mpc25xxfd_ecc.c`, `mcp25xxfd_ecc.h` | SRAM ECC and ECC status handling | SRAM integrity initialization/diagnostics |
| `mpc25xxfd_crc.c`, `mcp25xx_crc.h` | CRC-related interrupt/status controls | SPI integrity-related controls |
| `mcp25xxfd_debugfs.c/.h` | debugfs directory/register dumps | Development-time observability |
| `mcp25xxfd_int.h` | interrupt helper declarations | API declared, implementation absent from archive |

---

# 3. Per-device state: `struct mcp25xxfd_priv`

`base_probe()` calls `devm_kzalloc(&spi->dev, sizeof(*priv), GFP_KERNEL)`. The zeroed structure stores all state for this controller instance.

## Members and their purpose

- `struct spi_device *spi`: the Linux SPI device; used for SPI operations and device logging.
- `struct clk *clk`: host-side clock framework handle (external/reference clock).
- `model`: model enum, this source maps MCP2517FD to `0x2517`.
- `device_name`: stable string for debugfs / logging.
- `clock_freq`: effective controller clock frequency.
- `config.clock_pll`, `clock_div2`, `clock_odiv`: parsed/configured clock options.
- `clk_user_lock`: mutex protects clock-user bookkeeping.
- `clk_user_mask`: currently requested logical clock users.
- `clk_sleep_mask`: user mask saved across suspend.
- `power`: optional regulator handle.
- `spi_setup_speed_hz`, `spi_normal_speed_hz`, `spi_use_speed_hz`: slow safe speed, normal selected speed, current transfer speed.
- `spi_tx[]`, `spi_rx[]`: reusable buffers sized to controller SRAM constant.
- `spi_rxtx_lock`: protects use of reusable TX/RX buffers.
- `regs.osc`, `regs.iocon`, `regs.crc`, `regs.ecccon`: cached configuration register values.
- debugfs pointers: handles for created debugfs entries.

### Why per-device context matters

The driver can potentially bind multiple physical controllers. A global variable would cause one device's clock, SPI buffer, or cached register state to affect another. `spi_set_drvdata(spi, priv)` links the instance to the SPI device; helpers retrieve it through `spi_get_drvdata()`.

### Interview: `devm_kzalloc` vs `kzalloc`

- `kzalloc`: caller must eventually `kfree()` it on all paths.
- `devm_kzalloc`: device-managed; released when the device detaches.
- Managed allocation reduces unwind complexity, but does **not** automatically reverse hardware state such as regulator enable or a controller clock. Explicit shutdown still matters.

---

# 4. Deep dive: `mcp25xxfd_base_probe()`

## 4.1 Match device and validate IRQ

The `of_match_table` contains `"microchip,mcp2517fd"` and model data. The SPI ID table contains `"mcp2517fd"`.

```c
if (spi->irq <= 0)
    return -EINVAL;
```

Why check `<= 0`? An IRQ mapping can be zero or negative/invalid; the driver expects a real interrupt line.

**Debug**
- Confirm Device Tree compatible string, `status = "okay"`, `reg` (chip select), SPI controller and interrupt specifier.
- Check `spi->irq` in logs.
- IRQ pin polarity/trigger must match hardware and DT.
- An IRQ is needed by this source's probe requirements even though the full IRQ handler isn't included here.

## 4.2 Allocate and associate private data

```c
priv = devm_kzalloc(...);
spi_set_drvdata(spi, priv);
priv->spi = spi;
```

`spi_set_drvdata()` stores the pointer in the device; helper functions can find it later. The code then formats `device_name`, chooses model from OF match or SPI ID, and initializes `spi_rxtx_lock`.

**Debug**
- Ensure no helper is called before drvdata and `priv->spi` are set.
- Allocation failure returns `-ENOMEM`.
- Mutex must be initialized before any buffer helper can try locking it.

## 4.3 Clock initialization

```c
ret = mcp25xxfd_clock_init(priv);
if (ret)
    goto out_free;
```

This is a separate subsystem because the MCP controller's oscillator/PLL determines register-access reliability and allowable SPI speeds.

**Debug**
- Log the input/reference frequency and calculated effective clock.
- Verify the DT clock provider and clock rate.
- Inspect PLL/divider DT properties and validate permitted values.
- If oscillator-ready times out, use an oscilloscope to inspect clock at the controller pin.

## 4.4 SPI bus setup

```c
spi->bits_per_word = 8;
ret = spi_setup(spi);
```

This configures Linux SPI parameters. It is not the transfer itself.

**Debug**
- Check mode (CPOL/CPHA), CS, bits per word, max frequency and board wiring.
- Begin at a conservative SPI speed.
- `spi_setup()` failure is a host-side setup error; no chip register read has necessarily occurred yet.

## 4.5 Regulator

```c
priv->power = devm_regulator_get_optional(&spi->dev, "vdd");
...
mcp25xxfd_base_power_enable(priv->power, 1);
```

The helper returns success if regulator handle is null/error, treating supply as optional. If it exists, enable/disable is forwarded to regulator framework. `-EPROBE_DEFER` is specially propagated.

**Debug**
- Confirm `vdd-supply` mapping and regulator constraints.
- Measure controller VDD; software regulator success alone doesn't prove voltage at chip.
- Probe failure cleanup must disable power if it was successfully enabled.

## 4.6 Clock probe/start, CAN probe

The base layer asks clock helper to validate oscillator and start CAN clock, then calls `mcp25xxfd_can_probe()`.

This sequence is necessary because controller registers may not respond correctly until the oscillator/controller clock is stable.

**Debug**
- First verify SPI response from stable registers.
- Record OSC and CAN_CON values.
- If values are all-zero/all-one or inconsistent, prioritize electrical SPI, clock and power checks over CAN bus checks.

## 4.7 debugfs, interrupt disable, ECC

After CAN sanity tests:
- set up debugfs,
- disable controller interrupts during bring-up,
- enable ECC and initialize SRAM,
- stop CAN clock for low-power idle.

The source uses error labels to unwind. Read each `goto` as a reverse action chain, not as arbitrary jumps.

## 4.8 Error unwind: interview-level resource graph

```text
clock_init succeeds
  |
spi_setup succeeds
  |
power enable succeeds
  |
clock probe/start succeeds
  |
CAN probe succeeds
  |
debugfs created
  |
interrupt disable / ECC / clock stop
```

Failure cleanup should reverse only the resources acquired so far:

- `out_debugfs`: remove debugfs
- `out_ctlclk`: stop CAN clock
- `out_probe`: disable regulator
- `out_clk`: release host clock
- `out_free`: log failure; devm frees `priv` on detach/probe failure

**Interview question:** Why use goto cleanup in kernel C?
**Answer:** It creates a single unwind path for layered resource acquisition, avoids duplicated cleanup and reduces leaks. Each label must correspond to resources known to be acquired.

---

# 5. SPI protocol and `mpc25xxfd_cmd.c`

## 5.1 Command framing

The command helper builds a 2-byte command/address header using `mcp25xxfd_cmd_calc(instruction, address, cmd)`. The command set includes RESET, READ and WRITE (plus CRC/write-save variants defined by headers).

Conceptual transaction:

```text
CS asserted
MOSI: [command/address byte 0] [command/address byte 1] [data or dummy bytes...]
MISO: [ignored/header phase]   [ignored/header phase]   [register or SRAM data...]
CS deasserted
```

For a read, the host must continue clocking after command bytes to receive data. SPI is full-duplex: every clock shifts a bit out and a bit in.

## 5.2 `mcp25xxfd_cmd_sync_transfer()`

It assigns `priv->spi_use_speed_hz` to each `spi_transfer`, then invokes `spi_sync_transfer()`.

- `spi_sync_transfer()` is synchronous: it returns after transfer completion.
- The return value is the transport status; if nonzero, RX data should be treated as invalid.
- `speed_hz` is set per transfer to permit switching setup/normal speeds.

**Debug**
- Log instruction, address, byte count, current speed and return code.
- Compare SPI wire waveform to command bytes.
- Verify CS timing and whether transfer fragments keep CS asserted as required.
- Don't decode RX data if transfer status is failure.

## 5.3 Buffer allocation and locking

`mcp25xxfd_cmd_alloc_buf()`:
1. If requested length exceeds reusable buffer size, or `mutex_trylock()` fails, allocate heap memory.
2. If reusable buffers can be locked, use `priv->spi_tx` and `priv->spi_rx`.
3. Zero buffer(s) before use.

`mcp25xxfd_cmd_release_buf()`:
- If using reusable TX buffer, unlock mutex.
- Otherwise free heap TX block. In RX use, RX is laid out as the second half of the same allocation.

**Why not always use stack?**
SPI controller drivers may DMA from buffers; buffers must have safe lifetime and appropriate memory. This implementation explicitly puts transfer data in heap or device-private storage.

**Debug**
- Check allocation failure (`-ENOMEM`).
- Check every exit reaches release.
- Ensure `len` doesn't exceed buffer and chip limits.
- Run KASAN / kernel memory debug if a buffer overflow or lifetime issue is suspected.

## 5.4 Full-duplex vs half-duplex branch — important code review point

In `mcp25xxfd_cmd_write_then_read()`, full-duplex creates one transfer:
- `tx_buf = spi_tx`
- `rx_buf = spi_rx`
- length `tx_len + rx_len`
Then it copies RX starting at offset `tx_len`.

The half-duplex branch creates two transfers:
- first TX header (`xfer[0]`)
- then RX payload (`xfer[1]`, with `rx_buf = spi_rx + tx_len`)

**Review finding to investigate:** after the transfer, the code unconditionally copies from `xfer[0].rx_buf + tx_len`. In half-duplex, `xfer[0].rx_buf` is not assigned (it is NULL in the zeroed transfer array); the receive buffer was assigned to `xfer[1].rx_buf`. That makes the copy path appear unsafe for `SPI_MASTER_HALF_DUPLEX`. A strong interview answer is: “I spotted a branch-specific RX pointer issue; I would validate it on a half-duplex host and correct the copy source to the buffer used by the RX transfer, then test both host modes.” Do not assume the branch is safe just because it compiles.

## 5.5 `write_then_write()`

Concatenates command header and payload in one TX buffer:
```text
spi_tx = [header bytes][payload bytes]
```
Then sends one synchronous transfer.

**Debug**
- Inspect exact payload offset and transfer length.
- Confirm payload is converted to controller endian before transmission.
- Confirm data remains valid until synchronous transfer finishes.

## 5.6 Register helpers

- `readn()` / `writen()`: raw byte operations.
- `read_mask()` / `write_mask()`: read/write only the byte span represented by a bit mask.
- `read_regs()` / `write_regs()`: multiple 32-bit registers and endian conversion.
- `read()` / `write()`: full-register wrappers.
- `reset()`: sends reset command.

### Mask example

Mask `0x00ff0000` selects byte 2 of a 32-bit word. Helpers calculate first/last byte, move the SPI register address by the byte offset, and read/write only that slice.

Why masks? Avoid touching unrelated fields in a register, particularly when a register contains mixed control/status bits.

### Endian conversion

The controller registers are little-endian. `cpu_to_le32`-style conversion is needed before writing and `le32_to_cpu`-style conversion after reading. Never assume host CPU endian.

**Review note:** code uses `bytes / sizeof(bytes)` where `bytes` is a `u32` function parameter. `sizeof(bytes)` is size of that parameter (typically four bytes), so it is effectively the count of 32-bit values, but `sizeof(u32)` would express intent more clearly.

---

# 6. CAN controller mode deep dive: `mcp25xxfd_can.c`

## 6.1 `mcp25xxfd_can_get_mode()`

1. Reads `MCP25XXFD_CAN_CON`.
2. Masks `OPMOD`.
3. Shifts field into a mode value.
4. Returns the mode, or a negative SPI error.

This distinction matters: a nonnegative return is a mode; a negative return is an error. Don't confuse the two.

## 6.2 `mcp25xxfd_can_switch_mode()`

Detailed algorithm:

```text
if caller supplied reg pointer:
    read current CAN_CON and get current OPMOD
else:
    use local dummy register for initialization/sleep path

clear REQOP and OPMOD fields
insert requested mode into REQOP
insert requested mode into cached OPMOD field
if requested mode is Sleep:
    fake cached OSC sleep state
write CAN_CON
if Sleep:
    return immediately (chip stops responding)
else:
    repeat up to 256 times:
        read CAN_CON
        if actual OPMOD == requested mode:
            return success
return -ETIMEDOUT
```

The `REQOP` field is a request; `OPMOD` represents the effective mode. The driver polls the actual state after write. That is a robust driver pattern: “write request, then read back until condition or timeout.”

**Debug**
- Log `CAN_CON` before/after and requested mode.
- Separate SPI errors from timeout.
- Poll count and timeout assumptions should be checked against datasheet and clock conditions.
- If mode never changes, check oscillator/controller clock and SPI readback.
- Sleep is special: do not continue reading the controller after it enters sleep because it may no longer respond.

## 6.3 `mcp25xxfd_can_probe()`

1. Read `TXQCON`.
2. Verify `TXEN` is set; this is used as a sanity signature / SPI quality check.
3. Read current CAN mode.
4. If already Configuration mode, test transition to Internal Loopback and back.
5. If register is zero, reject the device.
6. If another unexpected mode, attempt Configuration mode, then loopback/config test.

### What does this test establish?

It tests that:
- register read path appears functional,
- controller responds with plausible state,
- mode request and status transition work.

It does **not** establish:
- external transceiver works,
- CAN bus has termination,
- a remote node is present,
- arbitration or real CAN FD frame transfer works.

Interview line: “Probe does a minimal identity/functional sanity check, not a network traffic test.”

---

# 7. Clock subsystem: `mcp25xxfd_clock.c`

## 7.1 Why a clock manager?

Some operations need controller clock (CAN register/mode access), others may not. The code tracks logical users with a bitmask and mutex so the clock isn't stopped while an active user still needs it.

```text
requestor A start -> set bit A
requestor B start -> set bit B
A stop            -> clear bit A (clock remains if B active)
B stop            -> clear bit B (now no users; clock can stop)
```

This is a reference-count-like scheme using a user bitmask rather than a numeric count. Each user bit should be unique and start/stop balanced.

## 7.2 Clock initialization concepts

The code parses clock settings and derives:
- source/reference rate,
- PLL use,
- divide-by-two / output divider settings,
- effective controller clock,
- conservative setup SPI frequency,
- normal SPI frequency.

PLL may be used with a low reference input (the file comment notes 4 MHz can be PLL'd to 40 MHz). Never blindly assume a clock rate: derive it from DT and code.

## 7.3 Oscillator readiness

The helper polls readiness fields in OSC, such as oscillator/PLL/system clock-ready bits. A timeout means the controller's clock path did not become ready in expected time.

**Debug method**
1. Log raw OSC register each poll (rate limited).
2. Decode PLLEN, PLLRDY, OSCRDY, SCLKRDY per `regs.h`.
3. Scope reference clock at chip pin.
4. Validate power and configuration.
5. Check the chosen SPI speed isn't too high during early startup.

## 7.4 Start/stop balance

**Interview question:** What if `clock_start()` is called twice for the same bit?
A bitmask can't represent “two independent references” from the same caller; start/stop semantics must be respected. Review callers and ensure a user's start is paired exactly once with stop.

Debug output worth adding:
- caller/user bit,
- old mask and new mask,
- OSC state,
- whether hardware clock was physically started/stopped,
- mutex acquisition and return status.

## 7.5 Suspend/resume

Suspend:
- snapshot current `clk_user_mask` into `clk_sleep_mask` under lock,
- disable interrupts,
- stop the saved clock users,
- disable regulator power.

Resume:
- re-enable power,
- if saved mask is empty, no clock restart needed,
- restart clock for saved users,
- clear sleep mask,
- re-enable interrupts.

**Code review point:** resume ignores the return from `mcp25xxfd_base_power_enable(priv->power, 1)` and returns `0` if clock start fails. For robust production code, analyze whether these errors should be propagated rather than silently treated as successful resume. The exact policy depends on kernel PM expectations, but failures should be observable.

---

# 8. ECC / SRAM and CRC helpers

## 8.1 ECC (`mpc25xxfd_ecc.c`)

ECC provides error detection for controller SRAM. The enable sequence in this snapshot:
- enables ECC control,
- initializes SRAM contents (the base probe comment indicates setup is performed),
- can configure/clear ECC interrupt status.

Why initialize SRAM after enabling ECC? ECC parity/check bits need known values. Reading uninitialized SRAM with ECC active can create spurious ECC errors.

Debug:
- log ECCCON/ECCSTAT before and after,
- print SRAM chunk address and size,
- check all addresses are within controller SRAM range,
- classify single-bit vs double-bit error,
- clear status only after recording it.

## 8.2 CRC (`mpc25xxfd_crc.c`)

This file updates CRC-related interrupt/status bits through cached register state. CRC status and SPI electrical failures are different:
- CRC failure: transfer framing/data integrity check fails.
- SPI electrical failure: wrong edges/bytes, no response, noise, speed/mode/wiring.

Debug:
- record raw status and expected operation,
- verify command format and byte count,
- avoid clearing flags before collecting evidence.

---

# 9. Debugfs and observability

`mcp25xxfd_debugfs.c` creates register-related debug entries. It is a useful window into state, but it is not a hardware analyzer.

Use debugfs to:
- compare registers before/after initialization,
- inspect cached and hardware values,
- confirm mode, clock and ECC setup.

Caution: arbitrary register writes can change live hardware state and cause invalid operation. Prefer reads/dumps during debugging.

---

# 10. Practical debug plan: staged bring-up

## Stage 0 — board / wiring (before kernel logs)

Checklist:
- VDD at the IC and ground reference
- oscillator/reference clock at controller pin
- SPI CS/SCLK/MOSI/MISO continuity
- correct SPI mode and frequency
- IRQ line and polarity
- transceiver supply and CANH/CANL termination (only for external bus tests)

Use scope/logic analyzer; software cannot repair wiring.

## Stage 1 — driver binding

```bash
dmesg -w
ls -l /sys/bus/spi/devices/
ls /sys/bus/spi/drivers/
```

Questions:
- Does SPI device exist?
- Does compatible match?
- Did probe run?
- Which first error code is returned?

## Stage 2 — known register read

Before complex configuration:
- read a stable known register several times,
- compare raw bytes and converted 32-bit value,
- try setup speed,
- lower SPI clock if values are unstable.

Symptoms:
| Symptom | First suspects |
|---|---|
| all `0xff` | MISO floating, CS not selected, wrong wiring/mode, device unpowered |
| all `0x00` | device not responding, MISO grounded, wrong CS, reset/clock issue |
| values change randomly | SPI timing/noise, too-fast SCLK, CS edge, buffer/protocol bug |
| valid first read then fail | clock state change, power issue, speed switch, transfer framing |

These are heuristics, not absolute diagnosis.

## Stage 3 — SPI transaction trace

Instrument `mcp25xxfd_cmd_sync_transfer()`:
- register/command,
- tx length/rx length,
- current speed,
- transfer return,
- data bytes (limit dump size).

Use dynamic debug if configured:
```bash
mount -t debugfs none /sys/kernel/debug
# Adjust filename/pattern to module and kernel source path:
echo 'file mpc25xxfd_cmd.c +p' > /sys/kernel/debug/dynamic_debug/control
```

On logic analyzer confirm:
- command header is correct,
- address byte order,
- MOSI data,
- dummy clocks for read,
- CS remains active across required phases,
- MISO starts at expected byte offset.

## Stage 4 — oscillator and mode

Read OSC then CAN_CON:
- Are readiness bits asserted?
- Is current mode plausible?
- Does REQOP request take effect in OPMOD?
- Is error a transport failure or `-ETIMEDOUT`?

For mode timeout, do not immediately blame CANH/CANL. This probe mode test is internal; investigate controller clock, SPI register access and mode logic first.

## Stage 5 — ECC/SRAM

- ECC enable should succeed.
- Initialize SRAM using bounded chunks.
- Check offset, length, return code per chunk.
- inspect ECC status after initialization.

## Stage 6 — external CAN network (requires full driver and transceiver)

Only after a complete SocketCAN interface is registered:
```bash
ip -details link show can0
ip link set can0 up type can bitrate 500000
candump can0
cansend can0 123#11223344
```

This archive alone does not supply the full interface, so these commands may not work from this code snapshot.

---

# 11. Debug instrumentation pattern

A useful kernel debugging style:

```c
ret = mcp25xxfd_cmd_read(priv->spi, MCP25XXFD_CAN_CON, &reg);
if (ret) {
    dev_err(&priv->spi->dev,
            "CAN_CON read failed: ret=%d\n", ret);
    return ret;
}

dev_dbg(&priv->spi->dev,
        "CAN_CON=0x%08x OPMOD=%u REQOP=%u\n",
        reg,
        (reg & MCP25XXFD_CAN_CON_OPMOD_MASK) >>
            MCP25XXFD_CAN_CON_OPMOD_SHIFT,
        (reg & MCP25XXFD_CAN_CON_REQOP_MASK) >>
            MCP25XXFD_CAN_CON_REQOP_SHIFT);
```

Debug principle:
- `dev_err`: actionable failures.
- `dev_warn`: unusual state but possibly recoverable.
- `dev_dbg`: high-detail tracing.
- avoid unbounded log output in polling loops; rate-limit or log every N iterations.
- always preserve and inspect return codes.

---

# 12. Interview questions: deeper answer framework

## Q1. Explain Linux SPI driver probe.
**Answer framework:** Device Tree/SPI ID match → SPI core invokes probe → validate IRQ → allocate per-device context → initialize clock/SPI/power → verify hardware registers → initialize controller memory/integrity → create debug interface → unwind resources on failure.

## Q2. Why separate base, clock, command, and CAN modules?
**Answer:** separation of concerns. Base owns lifecycle; command module owns transport/protocol framing; clock module owns clock states/concurrency; CAN module owns controller modes. This improves readability, testing and debugging.

## Q3. Why synchronous SPI?
**Answer:** these probe operations are sequential configuration steps and need results immediately. Synchronous calls simplify error propagation. For high-throughput CAN data path, async/queued approaches and IRQ/NAPI would generally be appropriate.

## Q4. Why use mutex?
**Answer:** sleeping SPI operations cannot be performed under a spinlock. Mutex protects shared reusable buffers and clock-user state in contexts that may sleep. Confirm the call context is allowed to sleep.

## Q5. What is the difference between `REQOP` and `OPMOD`?
**Answer:** REQOP asks the controller to change mode; OPMOD reports the mode the controller has actually entered. Driver writes request then polls actual state.

## Q6. Why internal loopback?
**Answer:** sanity test internal controller mode transitions without external bus dependencies. It does not test transceiver, CAN wiring or remote node.

## Q7. Why check TXQCON.TXEN?
**Answer:** a known expected register bit is used as a sanity check for plausible register access and SPI signal quality. It is not a complete device identification proof.

## Q8. How do you debug SPI read `0xff`?
**Answer:** verify power, CS, MISO, SPI mode, clock, command/address, SCLK speed and waveform; check transfer status; read known register at low speed; compare repeated results.

## Q9. How do you debug mode-switch timeout?
**Answer:** distinguish SPI error from timeout; capture CAN_CON before/after; decode REQOP/OPMOD; check OSC/PLL ready; verify register write/read and datasheet timing.

## Q10. What does ECC initialization do?
**Answer:** enables SRAM error checking and initializes memory/parity state so subsequent SRAM accesses can be checked reliably.

## Q11. What is the purpose of `devm_*`?
**Answer:** automatic resource lifetime tied to device detach. It simplifies software allocation cleanup, but does not substitute for disabling hardware resources explicitly.

## Q12. What issue did you find in review?
**Answer:** half-duplex branch in `write_then_read()` assigns RX to `xfer[1].rx_buf`, but the common copy uses `xfer[0].rx_buf`; investigate and fix this pointer selection. Explain test: build with half-duplex SPI controller, perform register read, validate returned bytes and memory safety.

## Q13. Is it production-ready SocketCAN?
**Answer:** No, the supplied archive is bring-up-focused. It lacks network-device registration and complete TX/RX/FIFO/IRQ/NAPI integration. It can be used to discuss SPI access, clock and controller initialization, but not a completed CAN interface.

---

# 13. Interview walkthrough — how to present this project

Use a 2-minute answer:

> “The MCP2517FD is an external CAN-FD controller connected to Linux over SPI. The driver is divided into a base lifecycle layer, command/SPI transport, clock manager, CAN mode helper, and ECC/CRC/debugfs helpers. During probe, the SPI core matches the Device Tree compatible and calls the base probe. It validates the IRQ, allocates a per-device private structure, initializes clock settings, configures SPI, enables the optional regulator, verifies oscillator readiness, and starts the controller clock. It then reads controller registers and checks mode transitions using internal loopback. After that, it disables interrupts, initializes ECC SRAM, and stops the CAN clock for low power. Debugging is staged: validate electrical power/clock/SPI first, inspect known registers, check transfer return codes and wire framing, then validate mode and ECC. The archive is a bring-up snapshot and does not contain the full SocketCAN TX/RX implementation.”

For follow-up, be ready to sketch:
- probe call graph,
- SPI read transaction,
- `REQOP` vs `OPMOD`,
- clock user mask,
- resource unwind sequence,
- how you diagnosed a register-read failure.

---

# 14. Recommended code-reading order

1. `mcp25xxfd_priv.h` — state, locks, buffers.
2. `mcp25xxfd_base.c` — probe and cleanup labels.
3. `mcp25xxfd_cmd.h` — instruction definitions.
4. `mpc25xxfd_cmd.c` — command framing and SPI buffer flow.
5. `mcp25xxfd_regs.h` — register and field definitions.
6. `mcp25xxfd_clock.c` — clock calculations, readiness, users.
7. `mcp25xxfd_can.c` — mode logic.
8. ECC, CRC, debugfs.

For each function, write down:
**inputs → lock/context → hardware side effect → return status → failure unwind → debug observation.**

That pattern is valuable in Embedded Linux driver interviews.

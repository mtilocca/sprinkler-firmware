# 12. Firmware guidelines (Zephyr)

For the Claude Code session that writes the firmware. Read [11-firmware-context.md](11-firmware-context.md) first: it has the pins, the hardware facts and the open questions. This file is how to work.

## Ground rules

1. **Valves are the safety-critical part.** Everything else can fail soft; a valve stuck open floods a garden. See "Safety rules" below. These are requirements, not suggestions.
2. **Don't invent facts.** If something is in the "Facts to fill in" list in doc 11 (sensor protocol, Modbus role, calibration, antenna path), ask the owner. Do not pick a value silently.
3. **Don't touch the hardware files.** `hardware/` is generated (SKiDL, scripts, KiCad). If firmware needs a hardware change, write it down for the owner and stop. Pin assignments are fixed by the built boards.
4. **Verify against the real Zephyr version.** Driver names, Kconfig symbols and devicetree bindings change between releases. Pin one Zephyr release in the firmware README, then check each binding in that release's `dts/bindings` and `drivers/` before using it. The names below are from memory and must be checked.
5. **Small steps, each flashed and tested on the board.** Don't write all the modules and then try to boot.
6. Keep it simple. No extra frameworks, no abstractions for hardware we don't have.

## Setup and layout

- Put firmware in `firmware/` at the repo root (`firmware/app/`, plus `firmware/boards/` for the custom board and `firmware/README.md`). Do not mix it into `hardware/`.
- Use a **west workspace** with the Zephyr SDK and the ESP32 HAL (`hal_espressif`). Record exact versions and the build/flash commands in `firmware/README.md`.
- Start by making the board build and print over USB-CDC or UART0. Zephyr has ESP32-S3 DevKit boards; this board is custom, so define it as an out-of-tree board (`esp32s3` SoC, the module's 8 MB flash, no PSRAM) with the devicetree below. Start from the closest devkit board, but do not copy its pin choices.
- Flash and debug over USB-C (hold BOOT, tap RESET) or UART0 on J2.
- Suggested module layout under `firmware/app/src/`: `valves`, `power_monitor`, `leds`, `modbus_dev`, `lora_rx`, `net` (later), `main`. One header per module.

## Devicetree (from the pin map)

Define in the board's devicetree, with aliases so the code never hardcodes a GPIO number:

- `valve0..3` gpios on GPIO4-7, active high, **initialised low**.
- LEDs `led-ok`, `led-usr`, `led-com`, `led-err` on GPIO38-41.
- ADC channel for GPIO1 (ADC1_CH0) with the 12 V divider ratio 22/(100+22) in a comment or a Kconfig value.
- UART1: TX GPIO17, RX GPIO18; RS485 direction on GPIO16. For Modbus use Zephyr's Modbus subsystem (`zephyr,modbus-serial`, with `de-gpios` for the direction pin if the binding in your release supports it), or the UART's RS485 RTS mode if the ESP32 driver in your release supports it. Check which one works; the driver must be enabled only while transmitting.
- SPI for the radio: SCK 36, MOSI 35, MISO 37, CS 42. `semtech,sx1262` node (`drivers/lora/sx126x`): reset GPIO48 (active low), busy GPIO2, dio1 GPIO47, RX-enable GPIO21, **`dio2-tx-enable`**, **DIO3 TCXO voltage 1.8 V** with a startup delay. Check the exact property names in your release.
- Native USB on GPIO19/20 for the console. UART0 (GPIO43/44) as a second console or log backend.
- Leave GPIO3, 8-15, 45, 46 unconfigured.

## Safety rules (valves)

- All valves **off at boot**, before anything else is initialised. The hardware pull-downs also guarantee this, but the code must not rely on them alone.
- A valve turns on only if: the 12 V reading is above the low-voltage limit **and** fewer than the allowed number of valves are on (default 2; make it a Kconfig/runtime setting that follows the valve current, see doc 02).
- **Maximum on-time per run** (default 30 min), enforced in the valve module itself with its own timer, not in a caller. Timeout always turns the valve off.
- Low 12 V (default: stop below 11.0 V, restart at 12.0 V, with hysteresis; for LiFePO4): turn all valves off and keep a fault flag until the rail recovers.
- Lost schedule or lost communication does not leave a valve on: every "on" command carries a duration, and the valve falls back to off when it expires.
- Enable the **task watchdog** and the SoC watchdog. A hung or crashed firmware must end with valves off (reset sets the GPIOs low, and the pull-downs hold them).
- Treat the valve module as the only code that writes the valve GPIOs. Everything else sends it requests.
- Reading 12 V needs the ADC calibration factor (measure once against a multimeter, store it in settings/NVS). Use the default ratio until then and mark readings as uncalibrated.

## Architecture (keep it small)

- A **valve manager** with an explicit state machine (off, on, fault) per valve, driven by a message queue or a work queue. Public API: `valves_request(id, duration_s)`, `valves_off(id)`, `valves_off_all()`, `valves_status()`.
- A **housekeeping loop** at 1 Hz: read 12 V, check limits, update LEDs, kick watchdog.
- **LEDs:** OK (green) steady when healthy; USR (yellow) free for application state; COM (blue) blinks on Modbus or LoRa activity; ERR (red) on any fault (low voltage, valve timeout, radio failure).
- **Modbus RTU** device first (slave only unless the owner says otherwise). Example registers: valve commands (with duration), valve status, 12 V reading, fault bits, uptime. Keep the register map in `firmware/README.md` or a doc in `docs/`.
- **LoRa receive** as its own thread: receive packets, log them, pass parsed readings to whoever needs them (a queue). Receive-only first. No transmit until the owner asks (duty-cycle rules apply).
- Wi-Fi / NTP / OTA come **after** the above works. If added, they must not be able to block the valve manager.

## Pitfalls specific to this board

- **N8 module only.** The N16R8 variant (octal PSRAM) uses GPIO35-37, which are the LoRa SPI pins, so it is **not** a drop-in replacement on Rev C.
- GPIO3, 45, 46 are strapping pins; leave them alone.
- The RS485 transceiver has an isolated supply; if the bus side shows nothing, check VISO before blaming the code.
- The 3.3 V LDO has little headroom on USB alone: Wi-Fi bursts plus the radio can brown out. Test from the 12 V input for anything real.
- DIO2 must be set as the RF-switch control and RXEN driven high while receiving, or the radio hears nothing.
- ADC readings on the ESP32-S3 are non-linear and noisy: average several samples, and use the calibration factor.

## Testing

- **Host tests (no hardware):** put the valve-manager logic (limits, timeouts, hysteresis) in code that doesn't touch hardware directly and test it with `ztest` on `native_sim`. These are the tests that matter most.
- **Board tests**, in this order, each one flashed and checked before moving on:
  1. Console output over USB.
  2. LEDs.
  3. 12 V reading against a multimeter (then calibrate).
  4. One valve on a dummy load (a 12 V lamp or resistor) with a current-limited supply: on, off, timeout, low-voltage cutoff, reset while on.
  5. RS485 loopback with a USB-RS485 adapter, check DE timing.
  6. LoRa: receive from a known transmitter, log RSSI/SNR. Only then parse payloads.
  7. Real valves.
- Never test a new valve path with real valves first.

## Order of work (suggested)

1. Board definition and a blinking LED with console output.
2. Valve manager with host tests, then on the board with a dummy load.
3. 12 V monitor and the low-voltage cutoff.
4. Modbus RTU slave.
5. LoRa receive and logging (ask the owner for the sensor protocol first).
6. Persistent settings (calibration, limits).
7. Wi-Fi, NTP, OTA (only if wanted).

## What to report back to the owner

At the end of each step: what you built, what you tested on the board and what you only tested on the host, and anything that looked wrong in the hardware docs. If the code or the bring-up shows a difference from [11-firmware-context.md](11-firmware-context.md), say so so the doc can be corrected.

# 11. Firmware context: what the board is and where the project stands

Read this first, then [12-firmware-guidelines.md](12-firmware-guidelines.md). This file is the facts; the other one is how to work. Hardware details live in the other docs (01 requirements, 02 hardware, 03 pin map, 06 bring-up); this file summarises what firmware needs and points to them.

## What we are building

Firmware for a 12 V irrigation valve controller board (Rev C, 100 × 60 mm, built by JLCPCB, boards received in hand). The ESP32-S3 on it runs everything. Firmware is on **Zephyr RTOS**; there is no firmware code in the repo yet (only the notes in [04-firmware.md](04-firmware.md)).

The board does four jobs:

1. **Valves:** 4 × 12 V DC solenoid valves (low-side MOSFET per valve).
2. **Modbus RTU** over isolated RS485 (the board is a Modbus device, and it may also be a master; undecided).
3. **LoRa EU868 single-channel receiver/gateway** for the owner's own sensors (E22-900M22S, SX1262).
4. **Wi-Fi / BLE** from the ESP32-S3 module (time via NTP, remote control, OTA are plans, not decisions).

Power is a 12 V battery or wall adapter (10-15 V, never above 15 V). Solar charging and battery protection are on a **separate module**, not on this board. USB-C is for flashing and debug; with USB only, the logic runs and the valves cannot.

## Hardware facts firmware depends on

MCU: ESP32-S3-WROOM-1-N8 (8 MB flash, **no PSRAM**). Full table in [03-pinmap.md](03-pinmap.md).

| Function | GPIO | Notes |
|----------|------|-------|
| Valves 1-4 | 4, 5, 6, 7 | Active high. 100 kΩ pull-downs, so valves are off while the MCU boots or resets |
| 12 V monitor | 1 (ADC1_CH0) | 100 kΩ / 22 kΩ divider, ratio 0.18, so 15 V reads 2.7 V. Needs a one-time calibration against a multimeter |
| RS485 | 17 TX, 18 RX, 16 DE+/RE | UART1. DE and /RE are tied together on GPIO16. Driver on only while transmitting. Transceiver CA-IS3092W (isolated, 3.3 V logic) |
| LEDs | 38 green (OK), 39 yellow (USR), 40 blue (COM), 41 red (ERR) | Active high |
| LoRa SPI | 36 SCK, 35 MOSI, 37 MISO, 42 NSS | E22 module |
| LoRa control | 2 BUSY, 47 DIO1, 48 NRST, 21 RXEN | TXEN is wired to DIO2 on the board, so the radio's DIO2 must be configured as the RF-switch control. RXEN is on GPIO21 (high while receiving) |
| USB | 19 D−, 20 D+ | Native USB (console / flashing) |
| Debug UART0 | 43 TX, 44 RX | 4-pin header J2 (GND, TX, RX, 3V3) |
| Buttons | EN (reset), 0 (BOOT) | |
| Unused, no-connect | 3, 8-15, 45, 46 | 3, 45, 46 are strapping pins. Do not use them. No spare header on this revision |

LoRa module (E22-900M22S) specifics that firmware must handle:

- DIO2 controls the TX side of the RF switch; RXEN (GPIO21) must be driven high in receive.
- DIO3 supplies a **1.8 V TCXO**. Set it, with a startup delay.
- Output up to 22 dBm. EU868 duty-cycle rules apply to transmit (a receive-only gateway is not affected; acknowledgements would be).
- There are two possible antenna connections (the board's u.FL **J9** wired to the module's ANT pad, and the module's own IPEX connector). Which is active by default is **unverified**; this is a bring-up check, not a firmware matter.

Power facts that matter to behaviour:

- Valves run from the 12 V rail only. With USB only, the valves have no power, but GPIOs can still be driven, so the firmware must not assume "valve on" means water.
- USB-only 3.3 V has little margin (about 0.2 V of LDO headroom at 0.6 A); expect brownouts if Wi-Fi bursts and the radio all run from USB.
- Current limits: valve 1 A or less; default 2 valves on at once (3-4 if each draws 0.54 A or less). Details in [02-hardware.md](02-hardware.md).

## Where the project stands

| Item | State |
|------|-------|
| Schematic, PCB, fab files | Done (Rev C), in `hardware/`. ERC and DRC clean |
| Boards | Received. Assembled by JLCPCB (SMT); screw terminals and J2 soldered by hand |
| Bring-up | **Not recorded in the repo.** Follow [06-bringup.md](06-bringup.md) and write the results down (see "Facts to fill in" below) |
| Firmware | Not started. This doc and doc 12 are the starting point |
| Known unknowns | Antenna path (J9 vs module IPEX); the LoRa sensor protocol (see below); whether the board is a Modbus slave only |

## The LoRa gateway: read this before designing it

"Single channel" is deliberate. The sensors are the owner's own and are **LoRaWAN-class** devices. But:

- Zephyr's LoRa API is raw LoRa (one frequency, one spreading factor, one bandwidth), and the SX1262 here is a single-channel radio. A standard LoRaWAN end device hops across channels and data rates, so a single-channel receiver hears only a fraction of its uplinks. It works well if the sensors are set to one fixed channel and spreading factor.
- A full LoRaWAN network server is **not** on this board. What it can do is receive packets on one channel and parse them. If the sensors speak real LoRaWAN, the MIC/encryption needs the session keys; if they use a simple custom payload, parsing is trivial.

**Open question for the owner (do not guess):** what protocol do the sensors speak (custom payload, LoRaWAN with known keys, something else), and on which frequency, spreading factor and bandwidth? Ask before writing the radio layer. Until then, build receive-and-log only.

## Facts to fill in (owner knows, repo does not)

- [ ] Bring-up results: rails, USB enumeration, 12 V monitor calibration factor, RS485 loopback, valve test with the real valves.
- [ ] Which antenna path works for LoRa.
- [ ] Sensor protocol and radio parameters (above).
- [ ] Modbus role (slave only, or also master) and the register map wanted.
- [ ] Battery chemistry (low-voltage thresholds default to 12 V LiFePO4: stop below 11.0 V, restart at 12.0 V).
- [ ] Whether OTA is needed in the first version.

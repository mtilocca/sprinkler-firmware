<p align="center">
  <img src="docs/images/board-3d-iso.png" width="560" alt="3D render of the Sprinkler controller Rev C board: ESP32-S3 module, E22 LoRa module, USB-C and four valve terminals">
</p>

<h1 align="center">Sprinkler controller firmware</h1>

<p align="center">
  <a href="https://github.com/mtilocca/sprinkler-firmware/actions/workflows/ci.yml"><img alt="CI" src="https://img.shields.io/github/actions/workflow/status/mtilocca/sprinkler-firmware/ci.yml?logo=github&label=CI"></a>
  <img alt="Zephyr" src="https://img.shields.io/badge/Zephyr-4.5.0--rc1-7b1fa2">
  <img alt="MCU" src="https://img.shields.io/badge/MCU-ESP32--S3--WROOM--1--N8-0277bd">
  <img alt="C++" src="https://img.shields.io/badge/C%2B%2B-17-d2691e">
  <img alt="web UI" src="https://img.shields.io/badge/web%20UI-TypeScript%20%C2%B7%20Vite-0277bd">
  <img alt="tests" src="https://img.shields.io/badge/tests-unit%20%C2%B7%20integration%20%C2%B7%20smoke-558b2f">
  <img alt="stage" src="https://img.shields.io/badge/stage-bring--up%20preview-f9a825">
</p>

<p align="center"><b>Zephyr RTOS firmware for a 12 V, four-valve irrigation controller with LoRa, Modbus RTU and Wi-Fi. The board hosts its own web page.</b></p>

Rev C of the board (100 × 60 mm, ESP32-S3, E22-900M22S LoRa module, isolated RS485) runs everything on one MCU. Valve safety comes first: a valve that stays open floods a garden, so the valve rules live in one hardware-free, host-tested class (next step).

> [!NOTE]
> **Bring-up preview.** Only step 1 exists: LEDs, a Wi-Fi access point and a web page. It builds and the host tests pass, but it has **not been flashed to a board yet**. Valves, Modbus, LoRa and the rest are planned, not built. See [Status](#status).

## What it does today

- **Access point:** the board creates the Wi-Fi network `sprinkler` (`192.168.1.1`, DHCP for clients).
- **Web page:** `http://192.168.1.1:100/` shows board and firmware info, served from the firmware itself (gzip files in flash, no server needed).
- **LEDs:** green, yellow and blue chase; red stays off, it is the error LED.

<p align="center">
  <img src="docs/images/webui-preview.png" width="420" alt="The web page served by the firmware: board, SoC, firmware, Zephyr version, uptime, Wi-Fi network and address">
</p>

<sub>Screenshot of the real page from the firmware running on native_sim (the uptime value is illustrative).</sub>

## Quick start

```
scripts/build.sh            # builds the UI, then the firmware into build/   (-p always = pristine)
scripts/flash.sh            # USB-C: hold BOOT, tap RESET, then run
scripts/monitor.sh          # console on the native USB port (/dev/ttyACM*)
```

Join the `sprinkler` network (open, no password yet: set `CONFIG_SPRINKLER_AP_PSK` for WPA2) and open `http://192.168.1.1:100/`.

Needs the Zephyr workspace in `~/zephyrproject` (`v4.5.0-rc1-465-g87a40fa`, with `hal_espressif`), Zephyr SDK 1.0.1 and Node 18+. `source scripts/env.sh` activates them.

## Tests (no board needed)

```
scripts/test.sh unit          # ztest on native_sim + vitest
scripts/test.sh integration   # the real firmware binary on native_sim <-> HTTP client
scripts/test.sh smoke         # web bundle, boot, cross-build for the board + pin/config checks
```

Details and what they cannot prove: [docs/testing.md](docs/testing.md). CI runs the same commands ([ci.yml](.github/workflows/ci.yml)).

## Layout

| Folder | Content |
|--------|---------|
| `code/` | Zephyr app. Sources in `code/src/<component>/`, **one class per file**; `boards/`, `prj.conf`, `Kconfig*` |
| `code/webui/` | Vite + TypeScript frontend, embedded in the firmware |
| `config/boards/custom/sprinkler_rev_c/` | Out-of-tree board: devicetree, pinctrl, defconfig |
| `docs/` | [Architecture](docs/architecture.md) (Mermaid), [testing](docs/testing.md), [API schema](docs/api/info.schema.json) |
| `tests/` | `unit/`, `integration/`, `smoke/` |
| `scripts/` | build, flash, monitor, test, CI setup |

Board facts and open questions: [11-firmware-context.md](11-firmware-context.md). Working rules (valve safety, pitfalls): [12-firmware-guidelines.md](12-firmware-guidelines.md).

## Status

| Step | State |
|------|-------|
| Board definition, LEDs, access point, web page | built, host-tested, **not yet run on the board** |
| Valve manager + safety rules (host tests first) | next |
| 12 V monitor + low-voltage cutoff | planned |
| Modbus RTU slave | planned (role and register map to be decided) |
| LoRa receive and log | planned (sensor protocol to be decided) |
| Persistent settings | planned |
| OTA | not in v1 |

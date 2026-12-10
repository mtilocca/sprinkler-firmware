# Firmware architecture (draft)

Status: draft. Open items are in [11-firmware-context.md](../11-firmware-context.md) ("Facts to fill in").

## Repository layout

| Folder | Content |
|--------|---------|
| `docs/` | Architecture, decisions, register map, Mermaid diagrams (`docs/diagrams/`) |
| `config/` | Everything device specific: out-of-tree board definition (`boards/sprinkler_rev_c`), devicetree overlays, Kconfig fragments (`conf/`) |
| `code/` | The Zephyr application (`CMakeLists.txt`, `prj.conf`, `boards/`). Sources in `code/src/<component>/`, one class per file; frontend in `code/webui/` |

## Component map

```mermaid
flowchart TD
    subgraph Inputs
        MB[modbus]
        LR[lora]
        NET[wifi / ntp / ota]
    end
    subgraph Core
        V[valves<br/>only writer of valve GPIOs]
        PM[power_monitor<br/>12 V ADC]
        HK[housekeeping<br/>1 Hz loop]
        WD[watchdog]
        ST[settings<br/>NVS]
    end
    LED[leds]

    MB -- request(id, duration) --> V
    LR -- readings --> HK
    NET -. later, never blocks .-> V
    PM -- volts --> HK
    HK -- low-V state --> V
    HK --> LED
    HK --> WD
    ST -- calibration, limits --> PM
    ST -- limits --> V
```

## Valve safety state machine

```mermaid
stateDiagram-v2
    [*] --> Off: boot (all valves forced off first)
    Off --> On: request(duration) and V ok and count < max
    On --> Off: duration expired / off command
    On --> Fault: low 12 V / max on-time hit
    Off --> Fault: low 12 V
    Fault --> Off: 12 V above restart threshold
```

## Code conventions

- C++17, as in `embedded_sim`. **One class per file**: `Foo` lives in `foo.hpp` / `foo.cpp`.
- Each component folder is self-contained and has its own `CMakeLists.txt` section or library.
- Logic with no hardware access (e.g. the valve rules) is kept in its own class so it can be tested with `ztest` on `native_sim`.
- Only the `valves` component writes valve GPIOs. Everything else sends requests.
- No GPIO numbers in code: use devicetree aliases defined under `config/`.

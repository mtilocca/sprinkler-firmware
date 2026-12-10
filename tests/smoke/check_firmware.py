#!/usr/bin/env python3
"""Static checks on the real-board build output (no hardware needed).

    check_firmware.py <build dir>

The board is not always at hand, so the things that would be a nuisance to find on
the bench are asserted here: pin mapping from the generated devicetree, console choice,
Wi-Fi AP / DHCP / HTTP options, and that the image fits its partition.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

build = Path(sys.argv[1])
cfg = (build / "zephyr/.config").read_text()
dts = (build / "zephyr/zephyr.dts").read_text()
failures: list[str] = []


def check(ok: bool, msg: str) -> None:
    print(("ok    " if ok else "FAIL  ") + msg)
    if not ok:
        failures.append(msg)


def node_body(name: str) -> str:
    m = re.search(rf"\b{name}: {name} {{(.*?)\n\t\t}};", dts, re.S)
    return m.group(1) if m else ""


def num(x: str) -> int:
    return int(x, 0)


# --- Kconfig ---------------------------------------------------------------------
for sym in ("ESP32_WIFI_AP_STA_MODE", "NET_DHCPV4_SERVER", "HTTP_SERVER", "CPP"):
    check(f"CONFIG_{sym}=y" in cfg, f"CONFIG_{sym}=y")
check('CONFIG_SPRINKLER_AP_SSID="sprinkler"' in cfg, "AP SSID is 'sprinkler'")
check('CONFIG_SPRINKLER_AP_IPV4="192.168.1.1"' in cfg, "AP address is 192.168.1.1")
check("CONFIG_SPRINKLER_HTTP_PORT=100" in cfg, "web server port is 100")

# --- LEDs: GPIO38-41 = gpio1 pins 6..9 (pin map, doc 11) -----------------------------
for name, pin in (("led_ok", 6), ("led_usr", 7), ("led_com", 8), ("led_err", 9)):
    body = node_body(name)
    m = re.search(r"gpios = < &gpio1 (\w+) (\w+) >", body)
    check(bool(m) and num(m.group(1)) == pin and num(m.group(2)) == 0,
          f"{name} on GPIO{32 + pin}, active high")
for alias in ("led-ok", "led-usr", "led-com", "led-err"):
    check(re.search(rf"\b{alias} = &", dts) is not None, f"alias {alias}")

# --- Console / memory / strapping pins ------------------------------------------------
check(re.search(r"zephyr,console = &usb_serial", dts) is not None, "console on native USB")
check(re.search(r"reg = < 0x0 0x800000 >", dts) is not None, "8 MB flash")
pinmux = re.findall(r"pinmux = <(\w+)>", dts)
used = {int(m) for p in pinmux for m in re.findall(r"GPIO(\d+)", p)}
check(not used & {3, 45, 46}, f"strapping pins 3/45/46 untouched (used: {sorted(used)})")

# --- Image fits its partition ----------------------------------------------------------
size = (build / "zephyr/zephyr.bin").stat().st_size
m = re.search(r'label = "image-0";.*?\n\s*reg = < 0x[0-9a-f]+ (0x[0-9a-f]+) >', dts)
slot = num(m.group(1)) if m else 0
check(0 < size < slot, f"image {size // 1024} KiB fits slot0 {slot // 1024} KiB")
check(size < slot * 0.8, "image below 80% of slot0 (headroom for the next components)")

sys.exit(1 if failures else 0)

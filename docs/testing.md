# Testing and CI

The board is not required for any of this. Every CI job is one call to `scripts/test.sh`, so a failing job reproduces locally with the command on its `run:` line.

```
scripts/test.sh unit            # ztest on native_sim + vitest
scripts/test.sh integration     # whole firmware on native_sim <-> HTTP client
scripts/test.sh smoke           # web bundle, boot on native_sim, cross-build for the board
scripts/test.sh all
```

| Level | What | Where | Runs on |
|-------|------|-------|---------|
| Unit / C++ | `Led`, `LedBlinker` (against the GPIO emulator), `BoardInfo` JSON | `tests/unit/` (ztest, twister) | native_sim |
| Unit / web | `fmtUptime`, `fetchInfo`, contract with the JSON schema | `code/webui/tests/` (vitest) | Node |
| Integration | The real firmware binary: boot log, embedded gzip frontend, `/api/info` against `docs/api/info.schema.json`, 404/405, 4 parallel clients, uptime advancing | `tests/integration/app/` (pytest) | native_sim with host sockets |
| Smoke / web | Bundle builds, three files exist, gzip total under 50 KiB | `scripts/test.sh smoke web` | Node |
| Smoke / native | App boots, version line logged, no unexpected `<err>` | `scripts/test.sh smoke native` | native_sim |
| Smoke / esp32 | Cross-build for `sprinkler_rev_c`; then `tests/smoke/check_firmware.py`: LED pins GPIO38-41, console on native USB, 8 MB flash, strapping pins unused, AP/DHCP/HTTP options on, image fits slot0 with headroom | `tests/smoke/` | Zephyr SDK (xtensa) |

## What these tests cannot show

- The Wi-Fi access point itself (no radio on the host: the AP step logs an error on native_sim and the tests expect exactly that).
- Real GPIO levels on the board, USB enumeration, flashing, brown-outs on USB power.
- Anything electrical. Those stay in the bring-up checklist (doc 06) and are recorded when the board arrives.

## Rules for new components

1. Logic that decides something (limits, timeouts, state machines) goes in its own class with no hardware calls, with a ztest in `tests/unit/<component>/`.
2. Add the component to `tests/smoke/check_firmware.py` if it introduces a pin, a devicetree node or a Kconfig option the board depends on.
3. Anything that talks to the host over the network gets a case in `tests/integration/app/`.
4. The valve manager (next step) needs tests for: max on-time, concurrent-valve limit, low-voltage cutoff with hysteresis, off at boot, off on request expiry.

## CI

`.github/workflows/ci.yml`: unit-cpp, unit-web, integration-app, smoke-web, smoke-native, smoke-esp32. Zephyr is pinned in `scripts/ci/setup-zephyr.sh` (same commit as the local workspace) and cached. The ESP32 job installs only the ESP32-S3 toolchain of the Zephyr SDK and uploads `zephyr.elf` / `zephyr.bin` as an artifact.

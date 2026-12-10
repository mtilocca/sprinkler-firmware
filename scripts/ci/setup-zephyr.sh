#!/usr/bin/env bash
# Create a minimal, pinned Zephyr workspace (used by CI; works locally too).
#   scripts/ci/setup-zephyr.sh <workspace-dir>
# Needs git, cmake, ninja and a Python (ideally a venv) that may pip install.
# Zephyr at a fixed commit plus only the modules this firmware builds against (at the
# revisions that commit's west.yml names). The Zephyr SDK (only needed for the ESP32
# cross-build) is installed separately by the workflow.
set -euo pipefail
zephyr_sha=87a40fa6068d12d14a7a3521c3d12925da2cc37e # 4.5.0-rc1 development tree
modules=(hal_espressif hal_xtensa picolibc mbedtls tf-psa-crypto)

ws="${1:?workspace directory}"
mkdir -p "$ws"
ws="$(cd "$ws" && pwd)"

if [ ! -d "$ws/zephyr/.git" ]; then
  git init -q "$ws/zephyr"
  git -C "$ws/zephyr" fetch -q --depth 1 https://github.com/zephyrproject-rtos/zephyr "$zephyr_sha"
  git -C "$ws/zephyr" checkout -q --detach FETCH_HEAD
fi

python -m pip install -q west
(
  cd "$ws"
  [ -d .west ] || west init -l zephyr
  west update --narrow -o=--depth=1 "${modules[@]}"
  python -m pip install -q \
    -r zephyr/scripts/requirements-base.txt \
    -r zephyr/scripts/requirements-build-test.txt \
    -r zephyr/scripts/requirements-run-test.txt \
    -r modules/hal/espressif/zephyr/requirements.txt
  west blobs fetch hal_espressif # Wi-Fi libraries of the ESP32 build
)
echo "Zephyr workspace ready: export ZEPHYR_BASE=$ws/zephyr"

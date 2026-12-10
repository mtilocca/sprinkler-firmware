#!/usr/bin/env bash
# The one entry point for tests, used locally and by CI.
#
#   scripts/test.sh unit        [cpp|web]
#   scripts/test.sh integration [app]
#   scripts/test.sh smoke       [web|native|esp32]
#   scripts/test.sh all
#
# Without the second argument every part of that level runs. Nothing is flashed:
# the board is not needed. Environment: ZEPHYR_WORKSPACE / ZEPHYR_BASE (scripts/env.sh).
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
out="$here/build/test"

usage() { sed -n '3,7s/^# *//p' "$0" >&2; exit 2; }
step() { printf '\n=== %s ===\n' "$*"; }

# Run a command inside the Zephyr environment (subshell: its venv must not leak).
zephyr() (
  . "$here/scripts/env.sh"
  cd "$here"
  "$@"
)

native_app() { # <build dir> <extra conf>
  west build -p auto -b native_sim/native/64 -d "$1" "$here/code" -- -DEXTRA_CONF_FILE="$2"
}

web_deps() { [ -d "$here/code/webui/node_modules" ] || (cd "$here/code/webui" && npm ci); }

unit_cpp() {
  step "unit: C++ (ztest on native_sim)"
  zephyr west twister -T tests/unit -p native_sim/native/64 -O "$out/twister-unit" --clobber-output --inline-logs
}
unit_web() {
  step "unit: web (typecheck + vitest)"
  web_deps
  (cd "$here/code/webui" && npm run typecheck && npm test)
}

integration_app() {
  step "integration: whole firmware on native_sim <-> HTTP client"
  "$here/scripts/webui-build.sh" >/dev/null
  zephyr native_app "$out/app-e2e" "$here/tests/integration/app/native_sim.conf"
  APP_EXE="$out/app-e2e/zephyr/zephyr.exe" python3 -m pytest -q \
    -c "$here/tests/integration/app/pytest.ini" --rootdir="$here/tests/integration/app" \
    "$here/tests/integration/app"
}

smoke_web() {
  step "smoke: web bundle"
  web_deps
  "$here/scripts/webui-build.sh"
  local f total=0 n
  for f in index.html app.js app.css; do
    [ -s "$here/code/webui/dist/$f" ] || { echo "dist/$f missing" >&2; return 1; }
    n=$(gzip -9c "$here/code/webui/dist/$f" | wc -c); total=$((total + n))
  done
  echo "embedded size: $total bytes gzip"
  [ "$total" -lt 51200 ] || { echo "web bundle above the 50 KiB budget" >&2; return 1; }
}

smoke_native() {
  step "smoke: boot the app on native_sim"
  zephyr native_app "$out/app-smoke" "$here/tests/smoke/native_sim.conf"
  local log="$out/app-smoke/boot.log" line missing=0
  timeout 60 "$out/app-smoke/zephyr/zephyr.exe" -no-rt -stop_at=5 -no-color >"$log" 2>&1 ||
    { cat "$log"; echo "app exited with an error" >&2; return 1; }
  cat "$log"
  for line in 'app: sprinkler firmware [0-9]+\.[0-9]+\.[0-9]+'; do
    grep -qE "$line" "$log" || { echo "MISSING log line: $line" >&2; missing=1; }
  done
  # the only errors allowed on the host: there is no Wi-Fi radio
  if grep '<err>' "$log" | grep -vE 'no Wi-Fi AP interface|Wi-Fi AP failed' | grep -q .; then
    echo "unexpected error in the boot log" >&2; missing=1
  fi
  [ "$missing" = 0 ] && echo "smoke native: ok"
}

smoke_esp32() {
  step "smoke: cross-build for the real board + static checks"
  "$here/scripts/webui-build.sh" >/dev/null
  zephyr "$here/scripts/build.sh" -p always  # pristine: a stale cache would hide config changes
  python3 "$here/tests/smoke/check_firmware.py" "$here/build"
}

level="${1:-}"
part="${2:-}"
case "$level:$part" in
  unit:) unit_cpp; unit_web ;;
  unit:cpp | unit:web) "unit_$part" ;;
  integration:) integration_app ;;
  integration:app) integration_app ;;
  smoke:) smoke_web; smoke_native; smoke_esp32 ;;
  smoke:web | smoke:native | smoke:esp32) "smoke_$part" ;;
  all:) "$0" unit; "$0" integration; "$0" smoke ;;
  *) usage ;;
esac

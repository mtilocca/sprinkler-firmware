#!/usr/bin/env bash
# Usage: scripts/build.sh [extra west args...]   (e.g. -p always for a pristine build)
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
. "$here/scripts/env.sh"
"$here/scripts/webui-build.sh"
west build -b sprinkler_rev_c/esp32s3/procpu -d "$here/build" "$here/code" "$@" -- -DBOARD_ROOT="$here/config"

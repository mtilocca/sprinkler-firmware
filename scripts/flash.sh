#!/usr/bin/env bash
# Hold BOOT, tap RESET, then run this (USB-C, native USB port).
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
. "$here/scripts/env.sh"
west flash -d "$here/build" "$@"

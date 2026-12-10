#!/usr/bin/env bash
# Console over native USB (CDC). Usage: scripts/monitor.sh [/dev/ttyACM0]
exec python3 -m serial.tools.miniterm "${1:-/dev/ttyACM0}" 115200

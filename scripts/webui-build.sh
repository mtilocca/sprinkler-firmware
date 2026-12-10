#!/usr/bin/env bash
# Build the frontend into code/webui/dist (embedded at the next firmware build). Needs Node >= 18.
set -euo pipefail
cd "$(dirname "$0")/../code/webui"
[ -d node_modules ] || npm install
npm run build
for f in index.html app.js app.css; do printf '%-12s %7s bytes gzip\n' "$f" "$(gzip -9c "dist/$f" | wc -c)"; done

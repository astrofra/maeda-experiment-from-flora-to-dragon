#!/bin/sh
set -eu
FLORA_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ ! -f "$FLORA_ROOT/dist/wasm/flora-calendar/index.html" ]; then
    "$FLORA_ROOT/build-wasm.sh"
fi
printf 'Open http://localhost:%s/ in your browser. Ctrl-C stops the server.\n' "${1:-8000}"
exec python3 -m http.server "${1:-8000}" --bind 127.0.0.1 --directory "$FLORA_ROOT/dist/wasm/flora-calendar"

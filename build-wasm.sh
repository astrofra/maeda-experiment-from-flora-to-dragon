#!/bin/sh
set -eu
FLORA_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec "$FLORA_ROOT/wasm/build.sh" "$@"

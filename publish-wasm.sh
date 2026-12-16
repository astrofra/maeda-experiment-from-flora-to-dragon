#!/bin/sh
# Build the complete Flora Dragon site in docs/ for GitHub Pages.
set -eu
FLORA_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$FLORA_ROOT"

./build-wasm.sh --dragon
FLORA_SITE=dist/wasm/flora-dragon

verify_site() (
    cd "$1"
    LC_ALL=C shasum -a 256 --check --quiet SHA256SUMS
)

verify_site "$FLORA_SITE"
mkdir -p docs
# Delay replacements until the transfer finishes and preserve unrelated files.
rsync --recursive --checksum --delay-updates "$FLORA_SITE/" docs/
touch docs/.nojekyll
verify_site docs
printf 'Flora Dragon is ready in %s/docs/ for GitHub Pages.\n' "$FLORA_ROOT"

#!/bin/sh
set -eu
desktop_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$desktop_dir/build/classes"
javac --release 21 -d "$desktop_dir/build/classes" "$desktop_dir"/src/main/java/*.java
jar --create --file "$desktop_dir/build/flora-reference.jar" --main-class FloraReference \
    -C "$desktop_dir/build/classes" . -C "$desktop_dir/../archive/assets" ims
exec java -jar "$desktop_dir/build/flora-reference.jar" "$@"

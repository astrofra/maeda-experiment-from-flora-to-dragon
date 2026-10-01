#!/bin/sh
set -eu
desktop_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$desktop_dir/build/classes" "$desktop_dir/build/assets/ims"
cp "$desktop_dir"/../archive/assets/ims/*.gif "$desktop_dir/build/assets/ims/"
javac --release 21 -d "$desktop_dir/build/classes" "$desktop_dir"/src/main/java/*.java
jar --create --file "$desktop_dir/build/flora-reference.jar" --main-class FloraReference \
    -C "$desktop_dir/build/classes" .
exec java -jar "$desktop_dir/build/flora-reference.jar" "$@"

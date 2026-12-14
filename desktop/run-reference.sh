#!/bin/sh
set -eu
desktop_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
classes="$desktop_dir/build/classes"
main_class=FloraReference
jar_path="$desktop_dir/build/flora-reference.jar"
if [ "${1-}" = --studio ]; then
    shift
    classes="$desktop_dir/build/studio/classes"
    main_class=AfterFlora
    jar_path="$desktop_dir/build/after-flora.jar"
fi
mkdir -p "$classes" "$desktop_dir/build/assets/ims"
cp "$desktop_dir"/../archive/assets/ims/*.gif "$desktop_dir/build/assets/ims/"
if [ "$main_class" = AfterFlora ]; then
    javac --release 21 -d "$classes" "$desktop_dir"/src/main/java/*.java "$desktop_dir"/src/studio/java/*.java
else
    javac --release 21 -d "$classes" "$desktop_dir"/src/main/java/*.java
fi
jar --create --file "$jar_path" --main-class "$main_class" -C "$classes" .
exec java -jar "$jar_path" "$@"

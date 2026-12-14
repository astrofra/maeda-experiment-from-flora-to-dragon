#!/bin/sh
set -eu
desktop_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
classes="$desktop_dir/build/classes"
main_class=FloraReference
jar_path="$desktop_dir/build/flora-reference.jar"
case "${1-}" in
    --studio)
        shift
        classes="$desktop_dir/build/studio/classes"
        main_class=AfterFlora
        jar_path="$desktop_dir/build/after-flora.jar"
        ;;
    --studio-2)
        shift
        classes="$desktop_dir/build/studio2/classes"
        main_class=AfterFloraII
        jar_path="$desktop_dir/build/after-flora-2.jar"
        ;;
esac
mkdir -p "$classes" "$desktop_dir/build/assets/ims"
cp "$desktop_dir"/../archive/assets/ims/*.gif "$desktop_dir/build/assets/ims/"
case "$main_class" in
    AfterFloraII)
        javac --release 21 -d "$classes" "$desktop_dir"/src/main/java/*.java \
            "$desktop_dir"/src/studio/java/*.java "$desktop_dir"/src/studio2/java/*.java
        ;;
    AfterFlora)
        javac --release 21 -d "$classes" "$desktop_dir"/src/main/java/*.java "$desktop_dir"/src/studio/java/*.java
        ;;
    *)
        javac --release 21 -d "$classes" "$desktop_dir"/src/main/java/*.java
        ;;
esac
jar --create --file "$jar_path" --main-class "$main_class" -C "$classes" .
exec java -jar "$jar_path" "$@"

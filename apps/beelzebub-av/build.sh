#!/usr/bin/env sh
set -eu
APP_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$APP_ROOT/../.." && pwd)
SOURCE_ROOT="$REPO_ROOT/security/beelzebub-av"
BUILD="$APP_ROOT/build"
CLASSES="$BUILD/classes"

if [ -L "$BUILD" ] || [ -L "$CLASSES" ] || [ -L "$BUILD/beelzebub-av.jar" ] || [ -L "$BUILD/sources.list" ]; then
  echo "Refusing to build through a symbolic link." >&2
  exit 1
fi

# Reconstruct only from the repository's checksum-pinned source bundle.
"$REPO_ROOT/scripts/unpack-beelzebub-av-source.sh"
test -f "$SOURCE_ROOT/pom.xml"
test -f "$SOURCE_ROOT/src/main/java/dev/ivanvhs/beelzebub/Main.java"

rm -rf "$CLASSES"
mkdir -p "$CLASSES"
if command -v cygpath >/dev/null 2>&1; then
  find "$APP_ROOT/src/main/java" "$SOURCE_ROOT/src/main/java" -name '*.java' -print \
    | while IFS= read -r source_file; do cygpath -m "$source_file"; done > "$BUILD/sources.list"
else
  find "$APP_ROOT/src/main/java" "$SOURCE_ROOT/src/main/java" -name '*.java' -print > "$BUILD/sources.list"
fi
javac --release 21 -encoding UTF-8 -d "$CLASSES" @"$BUILD/sources.list"
if [ -d "$APP_ROOT/src/main/resources" ]; then cp -R "$APP_ROOT/src/main/resources/." "$CLASSES/"; fi
jar --create --file "$BUILD/beelzebub-av.jar" --main-class ai.duckos.beelzebub.Main -C "$CLASSES" .
printf 'Built unified BAV application: %s\n' "$BUILD/beelzebub-av.jar"

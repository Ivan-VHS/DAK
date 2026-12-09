#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BUILD="$ROOT/build"
CLASSES="$BUILD/classes"
TEST_CLASSES="$BUILD/test-classes"
"$ROOT/build.sh"
java -jar "$BUILD/beelzebub-av.jar" --self-test

if [ -L "$TEST_CLASSES" ] || [ -L "$BUILD/test-sources.list" ]; then
  echo "Refusing to compile tests through a symbolic link." >&2
  exit 1
fi
rm -rf "$TEST_CLASSES"
mkdir -p "$TEST_CLASSES"
find "$ROOT/src/test/java" -name '*.java' -print > "$BUILD/test-sources.list"
if [ -s "$BUILD/test-sources.list" ]; then
  javac --release 17 -encoding UTF-8 -cp "$CLASSES" -d "$TEST_CLASSES" @"$BUILD/test-sources.list"
  java -ea -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.context.ContextClassifierSelfTest \
    "$ROOT/src/main/resources/defense-context.v1.tsv"
fi

if [ -f "$ROOT/../../security/defense-context.v1.tsv" ]; then
  cmp "$ROOT/../../security/defense-context.v1.tsv" "$ROOT/src/main/resources/defense-context.v1.tsv"
fi

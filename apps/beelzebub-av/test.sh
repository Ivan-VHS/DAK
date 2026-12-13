#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
"$ROOT/build.sh"
java -jar "$ROOT/build/beelzebub-av.jar" --version
java -jar "$ROOT/build/beelzebub-av.jar" --help >/dev/null
java -jar "$ROOT/build/beelzebub-av.jar" --self-test
java -cp "$ROOT/build/beelzebub-av.jar" ai.duckos.beelzebub.PeInspectorSelfTest
java -cp "$ROOT/build/beelzebub-av.jar" ai.duckos.beelzebub.QuarantineSelfTest
java -cp "$ROOT/build/beelzebub-av.jar" ai.duckos.beelzebub.BytePatternSelfTest

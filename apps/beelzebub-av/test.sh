#!/usr/bin/env sh
set -eu
APP_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$APP_ROOT/../.." && pwd)
SOURCE_ROOT="$REPO_ROOT/security/beelzebub-av"
BUILD="$APP_ROOT/build"
CLASSES="$BUILD/classes"
TEST_CLASSES="$BUILD/test-classes"

"$APP_ROOT/build.sh"
java -jar "$BUILD/beelzebub-av.jar" --self-test
java -cp "$CLASSES" dev.ivanvhs.beelzebub.Main version
java -cp "$CLASSES" ai.duckos.beelzebub.Main --version
java -cp "$CLASSES" ai.duckos.beelzebub.Main --help >/dev/null

CLI_TMP="$(mktemp -d)"
trap 'rm -rf "$CLI_TMP"' EXIT
CLI_DATA="$CLI_TMP/data"
if command -v cygpath >/dev/null 2>&1; then CLI_DATA="$(cygpath -m "$CLI_DATA")"; fi
bav_cli() { java "-Ddak.bav.data=$CLI_DATA" -cp "$CLASSES" ai.duckos.beelzebub.Main "$@"; }
printf 'BAV CLI authenticated quarantine integration test\n' > "$CLI_TMP/payload.txt"
QUARANTINE_JSON="$(bav_cli --quarantine "$CLI_TMP/payload.txt")"
[ ! -e "$CLI_TMP/payload.txt" ]
QUARANTINE_ID="$(printf '%s\n' "$QUARANTINE_JSON" | sed -E 's/.*"id":"([0-9a-f-]+)".*/\1/')"
[ -n "$QUARANTINE_ID" ]
LIST_JSON="$(bav_cli --quarantine-list)"
case "$LIST_JSON" in *"$QUARANTINE_ID"*) ;; *) echo "Encrypted quarantine entry was not listed" >&2; exit 1 ;; esac
bav_cli --restore "$QUARANTINE_ID"
grep -qx 'BAV CLI authenticated quarantine integration test' "$CLI_TMP/payload.txt"

mkdir -p "$CLI_TMP/scan"
printf 'BAV CLI signature import integration test\n' > "$CLI_TMP/scan/known.bin"
KNOWN_HASH="$(sha256sum "$CLI_TMP/scan/known.bin" | awk '{print $1}')"
printf '%s|HIGH|CLI signature integration indicator\n' "$KNOWN_HASH" > "$CLI_TMP/feed.txt"
IMPORT_JSON="$(bav_cli --import-signatures "$CLI_TMP/feed.txt")"
case "$IMPORT_JSON" in *'"imported":1'*) ;; *) echo "CLI signature import did not persist one indicator" >&2; exit 1 ;; esac
if bav_cli --scan "$CLI_TMP/scan" > "$CLI_TMP/scan-report.json"; then
  echo "CLI scan missed the imported test indicator" >&2
  exit 1
else
  scan_status=$?
  [ "$scan_status" -eq 1 ] || exit "$scan_status"
fi
grep -q 'CLI signature integration indicator' "$CLI_TMP/scan-report.json"

if [ -L "$TEST_CLASSES" ] || [ -L "$BUILD/test-sources.list" ]; then
  echo "Refusing to compile tests through a symbolic link." >&2
  exit 1
fi
rm -rf "$TEST_CLASSES"
mkdir -p "$TEST_CLASSES"
if command -v cygpath >/dev/null 2>&1; then
  find "$APP_ROOT/src/test/java" "$SOURCE_ROOT/src/test/java" -name '*.java' -print \
    | while IFS= read -r source_file; do cygpath -m "$source_file"; done > "$BUILD/test-sources.list"
else
  find "$APP_ROOT/src/test/java" "$SOURCE_ROOT/src/test/java" -name '*.java' -print > "$BUILD/test-sources.list"
fi
if [ -s "$BUILD/test-sources.list" ]; then
  javac --release 21 -encoding UTF-8 -cp "$CLASSES" -d "$TEST_CLASSES" @"$BUILD/test-sources.list"
fi

if [ "${BAV_SKIP_POSIX_ONLY_SECURITY_SELFTEST:-0}" = "1" ]; then
  echo "Skipping POSIX permission-specific advanced self-test on this host; the full advanced suite runs on Linux CI."
else
  java -ea -cp "$CLASSES:$TEST_CLASSES" dev.ivanvhs.beelzebub.SecuritySelfTest
fi
java -ea -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.QuietDefensePolicySelfTest
java -ea -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.BytePatternSelfTest
java -ea -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.PeInspectorSelfTest
java -ea -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.QuarantineSelfTest
java -ea -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.ScannerEngineBudgetSelfTest
java -ea -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.context.ContextClassifierSelfTest "$APP_ROOT/src/main/resources/defense-context.v1.tsv"
java -ea -Djava.awt.headless=true -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.FirewallServiceSelfTest
java -ea -Djava.awt.headless=true -Ddak.bav.data="$CLI_TMP/firewall-ui-data" -cp "$CLASSES:$TEST_CLASSES" ai.duckos.beelzebub.FirewallPageSelfTest
cmp "$REPO_ROOT/security/defense-context.v1.tsv" "$APP_ROOT/src/main/resources/defense-context.v1.tsv"

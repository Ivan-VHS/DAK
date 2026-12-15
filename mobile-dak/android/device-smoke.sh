#!/bin/sh
set -eu

PACKAGE="org.ivanvhs.dakanthem"
ACTIVITY="${PACKAGE}/.MainActivity"
APK="${1:-}"
SERIAL="${2:-}"
OUT_DIR="${3:-dak-anthem-device-smoke-$(date -u +%Y%m%dT%H%M%SZ)}"

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

[ -n "$APK" ] || fail "usage: sh $0 <debug-apk> [device-serial] [output-directory]"
[ -f "$APK" ] || fail "APK not found: $APK"
command -v adb >/dev/null 2>&1 || fail "adb is not installed or not on PATH"

adb_cmd() {
    if [ -n "$SERIAL" ]; then
        adb -s "$SERIAL" "$@"
    else
        adb "$@"
    fi
}

if [ -z "$SERIAL" ]; then
    DEVICES="$(adb devices | awk 'NR > 1 && $2 == "device" && $1 !~ /^emulator-/ { print $1 }')"
    COUNT="$(printf '%s\n' "$DEVICES" | awk 'NF { n++ } END { print n+0 }')"
    [ "$COUNT" -eq 1 ] || fail "connect exactly one authorized physical Android device or pass its serial; found $COUNT"
    SERIAL="$(printf '%s\n' "$DEVICES" | awk 'NF { print; exit }')"
fi

STATE="$(adb_cmd get-state 2>/dev/null | tr -d '\r')"
[ "$STATE" = "device" ] || fail "device is not authorized/online: $SERIAL ($STATE)"

MODEL="$(adb_cmd shell getprop ro.product.model | tr -d '\r')"
MANUFACTURER="$(adb_cmd shell getprop ro.product.manufacturer | tr -d '\r')"
CODENAME="$(adb_cmd shell getprop ro.product.device | tr -d '\r')"
ANDROID_RELEASE="$(adb_cmd shell getprop ro.build.version.release | tr -d '\r')"
SDK="$(adb_cmd shell getprop ro.build.version.sdk | tr -d '\r')"
ABI="$(adb_cmd shell getprop ro.product.cpu.abi | tr -d '\r')"
QEMU="$(adb_cmd shell getprop ro.kernel.qemu | tr -d '\r')"

[ "$QEMU" != "1" ] || fail "emulator detected; this smoke test requires physical hardware"
[ -n "$SDK" ] || fail "could not read Android API level"
case "$ABI" in
    arm64-v8a|x86_64) ;;
    *) fail "unsupported primary ABI for this APK: $ABI" ;;
esac

umask 077
mkdir -p "$OUT_DIR"
if command -v sha256sum >/dev/null 2>&1; then
    APK_SHA="$(sha256sum "$APK" | awk '{print $1}')"
elif command -v shasum >/dev/null 2>&1; then
    APK_SHA="$(shasum -a 256 "$APK" | awk '{print $1}')"
else
    fail "sha256sum or shasum is required"
fi

{
    printf 'DAK ANTHEM physical-device smoke test\n'
    printf 'timestamp_utc=%s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    printf 'device_serial=%s\nmanufacturer=%s\nmodel=%s\ncodename=%s\n' "$SERIAL" "$MANUFACTURER" "$MODEL" "$CODENAME"
    printf 'android_release=%s\napi_level=%s\nprimary_abi=%s\n' "$ANDROID_RELEASE" "$SDK" "$ABI"
    printf 'package=%s\napk=%s\napk_sha256=%s\n' "$PACKAGE" "$APK" "$APK_SHA"
} > "$OUT_DIR/device-info.txt"

printf 'Installing DAK ANTHEM debug APK on %s (%s %s)\n' "$SERIAL" "$MANUFACTURER" "$MODEL"
if ! adb_cmd install -r "$APK" > "$OUT_DIR/install.txt" 2>&1; then
    cat "$OUT_DIR/install.txt" >&2
    fail "adb install failed"
fi
cat "$OUT_DIR/install.txt"

PACKAGE_PATH="$(adb_cmd shell pm path "$PACKAGE" 2>/dev/null | tr -d '\r' | sed -n '1p')"
case "$PACKAGE_PATH" in
    package:*) ;;
    *) fail "package manager does not report $PACKAGE installed" ;;
esac
printf '%s\n' "$PACKAGE_PATH" > "$OUT_DIR/package-path.txt"
adb_cmd shell dumpsys package "$PACKAGE" | grep -E 'versionName=|versionCode=' > "$OUT_DIR/package-version.txt" || true

adb_cmd shell am force-stop "$PACKAGE"
LAUNCH="$(adb_cmd shell am start -W -n "$ACTIVITY" 2>&1 | tr -d '\r')"
printf '%s\n' "$LAUNCH" | tee "$OUT_DIR/launch.txt"
printf '%s\n' "$LAUNCH" | grep -q 'Status: ok' || fail "ActivityManager did not report successful launch"

PID=""
ATTEMPT=0
while [ "$ATTEMPT" -lt 10 ]; do
    PID="$(adb_cmd shell pidof "$PACKAGE" 2>/dev/null | tr -d '\r' | awk '{print $1}')"
    [ -n "$PID" ] && break
    ATTEMPT=$((ATTEMPT + 1))
    sleep 1
done
[ -n "$PID" ] || fail "app process did not remain alive after launch"
printf 'pid=%s\n' "$PID" >> "$OUT_DIR/device-info.txt"

adb_cmd exec-out screencap -p > "$OUT_DIR/home-screen.png"
[ -s "$OUT_DIR/home-screen.png" ] || fail "screenshot capture is empty"

printf 'PASS: install, package registration, launch, process liveness and screenshot capture\n' | tee "$OUT_DIR/summary.txt"
printf 'Manual functional checks still required: CPU/memory/device context, K3, Reaper i64 and VentuSample offline preview.\n' >> "$OUT_DIR/summary.txt"
printf 'Evidence directory: %s\n' "$OUT_DIR"

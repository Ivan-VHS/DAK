#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "\${BASH_SOURCE[0]}")/../.." && pwd)"
WORK_DIR="$ROOT/build/duck-live"
OUTPUT="$ROOT/dist/DuckOS-Live-x86_64.iso"
QEMU_TEST=0

while (($#)); do
    case "$1" in
        --work-dir) [[ $# -ge 2 ]] || { echo "missing --work-dir value" >&2; exit 2; }; WORK_DIR="$2"; shift 2 ;;
        --output) [[ $# -ge 2 ]] || { echo "missing --output value" >&2; exit 2; }; OUTPUT="$2"; shift 2 ;;
        --qemu-test) QEMU_TEST=1; shift ;;
        -h|--help)
            echo "Usage: build_duck_live_iso.sh [--work-dir DIR] [--output FILE] [--qemu-test]"
            exit 0 ;;
        *) echo "unknown argument: $1" >&2; exit 2 ;;
    esac
done

if [[ "$(id -u)" -ne 0 ]]; then
    echo "build_duck_live_iso.sh must run as root (use sudo)" >&2
    exit 1
fi

require_tool() {
    command -v "$1" >/dev/null 2>&1 || {
        echo "required Live ISO build tool missing: $1" >&2
        exit 1
    }
}
for tool in lb xorriso mksquashfs debootstrap rsync tar python3; do require_tool "$tool"; done

WORK_DIR="$(mkdir -p "$WORK_DIR" && cd "$WORK_DIR" && pwd)"
OUTPUT_DIR="$(mkdir -p "$(dirname "$OUTPUT")" && cd "$(dirname "$OUTPUT")" && pwd)"
OUTPUT="$OUTPUT_DIR/$(basename "$OUTPUT")"

case "$WORK_DIR/" in
    "$ROOT/build/"*) ;;
    *) echo "refusing to replace work directory outside $ROOT/build: $WORK_DIR" >&2; exit 2 ;;
esac
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR/config/package-lists" \
         "$WORK_DIR/config/hooks/live" \
         "$WORK_DIR/config/includes.chroot/usr/share/dak/source"

echo "[1/4] Configure Debian Live x86_64 hybrid image"
(
    cd "$WORK_DIR"
    lb config \
        --distribution bookworm \
        --architectures amd64 \
        --binary-images iso-hybrid \
        --archive-areas "main contrib non-free-firmware" \
        --bootappend-live "boot=live components quiet console=ttyS0,115200n8"
)

echo "[2/4] Add the DAK desktop, installer and storage/firmware tools"
install -m 0644 "$ROOT/packaging/live-build/dak.list.chroot" \
    "$WORK_DIR/config/package-lists/dak.list.chroot"
install -m 0755 "$ROOT/packaging/live-build/0500-install-dak.hook.chroot" \
    "$WORK_DIR/config/hooks/live/0500-install-dak.hook.chroot"

if (( QEMU_TEST )); then
    install -m 0755 "$ROOT/packaging/live-build/0600-enable-duck-qemu-test.hook.chroot" \
        "$WORK_DIR/config/hooks/live/0600-enable-duck-qemu-test.hook.chroot"
fi

echo "[3/4] Stage exact source and the white Live desktop installer"
tar -C "$ROOT" \
    --exclude='./.git' --exclude='*/.git' \
    --exclude='./build' --exclude='./dist' \
    --exclude='*/build' --exclude='*/dist' \
    --exclude='*/node_modules' --exclude='*/__pycache__' \
    --exclude='*/.pytest_cache' --exclude='*/.mypy_cache' \
    --exclude='*/.venv' --exclude='*/CMakeFiles' \
    -cf - . | tar -C "$WORK_DIR/config/includes.chroot/usr/share/dak/source" -xf -

(
    cd "$WORK_DIR"
    echo "[4/4] Build the Live ISO (QEMU test mode=$QEMU_TEST)"
    lb build
)

BUILT_ISO="$WORK_DIR/live-image-amd64.hybrid.iso"
[[ -s "$BUILT_ISO" ]] || {
    echo "live-build did not produce $BUILT_ISO" >&2
    find "$WORK_DIR" -maxdepth 3 -type f -name '*.iso' -print
    exit 1
}
install -m 0644 "$BUILT_ISO" "$OUTPUT"
sha256sum "$OUTPUT" > "$OUTPUT.sha256"
sha256sum --check "$OUTPUT.sha256"
echo "Duck OS Live ISO ready: $OUTPUT"
echo "SHA-256: $(awk '{print $1}' "$OUTPUT.sha256")"

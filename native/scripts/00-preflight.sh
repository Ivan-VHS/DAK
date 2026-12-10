#!/usr/bin/env bash
set -Eeuo pipefail

NATIVE_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "$NATIVE_ROOT/.." && pwd)"
BUILD_ROOT="${BUILD_ROOT:-$REPO_ROOT/build/native}"
MIN_FREE_KB="${MIN_FREE_KB:-4194304}"

fail() {
    printf 'preflight: %s\n' "$*" >&2
    exit 1
}

require_command() {
    command -v "$1" >/dev/null 2>&1 || fail "missing command: $1"
}

[[ "$(uname -m)" == "x86_64" ]] || fail "the current kernel target is x86_64; runner architecture is $(uname -m)"

for command_name in clang ld.lld make python3 xorriso qemu-system-x86_64 sha256sum df awk find; do
    require_command "$command_name"
done

[[ -f "$NATIVE_ROOT/kernel/Makefile" ]] || fail "native/kernel/Makefile is missing"
[[ -f "$NATIVE_ROOT/boot/limine.conf" ]] || fail "native/boot/limine.conf is missing"
[[ -f "$NATIVE_ROOT/initramfs/mkinitramfs.py" ]] || fail "initramfs generator is missing"

[[ -n "${LIMINE_DIR:-}" ]] || fail "LIMINE_DIR must point to the directory containing Limine boot assets"
[[ -d "$LIMINE_DIR" ]] || fail "LIMINE_DIR does not exist: $LIMINE_DIR"
[[ -n "${LIMINE_TOOL:-}" ]] || fail "LIMINE_TOOL must point to the Limine host utility"
[[ -x "$LIMINE_TOOL" ]] || fail "LIMINE_TOOL is not executable: $LIMINE_TOOL"

for asset in limine-bios.sys limine-bios-cd.bin limine-uefi-cd.bin; do
    [[ -f "$LIMINE_DIR/$asset" ]] || fail "missing Limine asset: $LIMINE_DIR/$asset"
done

if [[ ! -f "$LIMINE_DIR/BOOTX64.EFI" && ! -f "$LIMINE_DIR/EFI/BOOT/BOOTX64.EFI" ]]; then
    fail "missing x86_64 UEFI application (BOOTX64.EFI) in $LIMINE_DIR"
fi

[[ -n "${SOURCE_DATE_EPOCH:-}" ]] || fail "SOURCE_DATE_EPOCH must be set"
[[ "$SOURCE_DATE_EPOCH" =~ ^[0-9]+$ ]] || fail "SOURCE_DATE_EPOCH must be a non-negative integer"

mkdir -p "$BUILD_ROOT"
available_kb="$(df -Pk "$REPO_ROOT" | awk 'NR == 2 { print $4 }')"
[[ "$available_kb" =~ ^[0-9]+$ ]] || fail "could not determine free disk space"
(( available_kb >= MIN_FREE_KB )) || fail "only ${available_kb} KiB free; need at least ${MIN_FREE_KB} KiB"

printf 'Duck boot-image preflight\n'
printf '  architecture:       %s\n' "$(uname -m)"
printf '  source epoch:       %s\n' "$SOURCE_DATE_EPOCH"
printf '  free disk:          %s KiB\n' "$available_kb"
printf '  build directory:    %s\n' "$BUILD_ROOT"
printf '  Limine assets:      %s\n' "$LIMINE_DIR"
printf '  Limine utility:     %s\n' "$LIMINE_TOOL"
printf '  clang:              %s\n' "$(clang --version | head -n 1)"
printf '  lld:                %s\n' "$(ld.lld --version | head -n 1)"
printf '  xorriso:            %s\n' "$(xorriso -version 2>&1 | head -n 1)"
printf '  QEMU:               %s\n' "$(qemu-system-x86_64 --version | head -n 1)"

#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "$BASH_SOURCE")/.." && pwd)"
source "$ROOT/boot/limine-toolchain.lock"

WORK_DIR="/tmp/duckos-boot-build"
TMP_ROOT="$(printenv TMPDIR || true)"
if [[ -n "$TMP_ROOT" ]]; then WORK_DIR="$TMP_ROOT/duckos-boot-build"; fi
OUTPUT="$ROOT/dist/DuckOS-Stage1-x86_64.iso"
PAYLOAD_DIR=""
KERNEL_ELF=""
VOLUME_ID="DUCKOS_STAGE1"
declare -a LOADER_MENU_ARGS=()

while (($#)); do
    case "$1" in
        --work-dir)
            [[ $# -ge 2 ]] || { echo "missing value for --work-dir" >&2; exit 2; }
            WORK_DIR="$2"; shift 2 ;;
        --output)
            [[ $# -ge 2 ]] || { echo "missing value for --output" >&2; exit 2; }
            OUTPUT="$2"; shift 2 ;;
        --payload-dir)
            [[ $# -ge 2 ]] || { echo "missing value for --payload-dir" >&2; exit 2; }
            PAYLOAD_DIR="$2"; shift 2 ;;
        --kernel)
            [[ $# -ge 2 ]] || { echo "missing value for --kernel" >&2; exit 2; }
            KERNEL_ELF="$2"; shift 2 ;;
        --volume-id)
            [[ $# -ge 2 ]] || { echo "missing value for --volume-id" >&2; exit 2; }
            VOLUME_ID="$2"; shift 2 ;;
        --efi-entry)
            [[ $# -ge 2 ]] || { echo "missing value for --efi-entry" >&2; exit 2; }
            LOADER_MENU_ARGS+=(--efi-entry "$2"); shift 2 ;;
        --bios-target)
            [[ $# -ge 2 ]] || { echo "missing value for --bios-target" >&2; exit 2; }
            LOADER_MENU_ARGS+=(--bios-target "$2"); shift 2 ;;
        -h|--help)
            echo "Usage: boot/build-iso.sh [--kernel ELF] [--work-dir DIR] [--output FILE] [--payload-dir DIR] [--volume-id LABEL]"
            exit 0 ;;
        *) echo "unknown argument: $1" >&2; exit 2 ;;
    esac
done

require_tool() {
    command -v "$1" >/dev/null 2>&1 || {
        echo "required tool not found: $1" >&2
        exit 1
    }
}
for tool in cmake ninja readelf curl tar sha256sum xorriso find make; do require_tool "$tool"; done

case "$(uname -m)" in
    x86_64|amd64) ;;
    *) echo "DAK stage-1 targets x86_64; host architecture is: $(uname -m)" >&2; exit 1 ;;
esac

[[ "$VOLUME_ID" =~ ^[A-Z0-9_]{1,32}$ ]] || {
    echo "volume id must use 1-32 uppercase letters, digits or underscores" >&2
    exit 2
}
if [[ -n "$PAYLOAD_DIR" && ! -d "$PAYLOAD_DIR" ]]; then
    echo "payload directory does not exist: $PAYLOAD_DIR" >&2
    exit 2
fi

mkdir -p "$WORK_DIR/download" "$WORK_DIR/toolchain" "$WORK_DIR/iso-root"
mkdir -p "$(dirname -- "$OUTPUT")"
WORK_DIR="$(cd -- "$WORK_DIR" && pwd)"
OUTPUT_DIR="$(cd -- "$(dirname -- "$OUTPUT")" && pwd)"
OUTPUT="$OUTPUT_DIR/$(basename -- "$OUTPUT")"

archive="$WORK_DIR/download/limine-binary.tar.xz"
if [[ -f "$archive" ]] &&
   ! printf '%s  %s\n' "$LIMINE_BINARY_SHA256" "$archive" | sha256sum --check --status; then
    rm -f "$archive"
fi
if [[ ! -f "$archive" ]]; then
    curl --fail --location --retry 3 --output "$archive" "$LIMINE_BINARY_URL"
fi
printf '%s  %s\n' "$LIMINE_BINARY_SHA256" "$archive" | sha256sum --check

toolchain_dir="$WORK_DIR/toolchain/limine"
mkdir -p "$toolchain_dir"
tar -xf "$archive" -C "$toolchain_dir"

limine_makefile="$(find "$toolchain_dir" -type f -name Makefile -print -quit)"
[[ -n "$limine_makefile" ]] || {
    echo "pinned Limine archive is missing its host-tool Makefile" >&2
    exit 1
}
limine_source_dir="$(dirname -- "$limine_makefile")"
make -C "$limine_source_dir"

find_one() {
    local filename="$1"
    local found
    found="$(find "$toolchain_dir" -type f -name "$filename" -print -quit)"
    [[ -n "$found" ]] || {
        echo "pinned Limine archive does not contain required file: $filename" >&2
        exit 1
    }
    printf '%s\n' "$found"
}

LIMINE_BIN="$(find_one limine)"
LIMINE_BIOS_SYS="$(find_one limine-bios.sys)"
LIMINE_BIOS_CD="$(find_one limine-bios-cd.bin)"


if [[ -z "$KERNEL_ELF" ]]; then
    KERNEL_BUILD_DIR="$WORK_DIR/cmake"
    cmake -S "$ROOT" -B "$KERNEL_BUILD_DIR" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DDAK_BUILD_NATIVE_DESKTOP=OFF
    cmake --build "$KERNEL_BUILD_DIR" --target dak_kernel_stage1 \
        --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
    KERNEL_ELF="$KERNEL_BUILD_DIR/kernel/dak-kernel-stage1.elf"
fi

[[ -f "$KERNEL_ELF" ]] || { echo "kernel ELF does not exist: $KERNEL_ELF" >&2; exit 1; }
KERNEL_ELF="$(cd -- "$(dirname -- "$KERNEL_ELF")" && pwd)/$(basename -- "$KERNEL_ELF")"
readelf -h "$KERNEL_ELF" | grep -q 'Class:.*ELF64'
readelf -h "$KERNEL_ELF" | grep -q 'Machine:.*Advanced Micro Devices X86-64'
readelf -S "$KERNEL_ELF" | grep -q '\.limine_requests'
readelf -l "$KERNEL_ELF" | grep -q 'LOAD'

iso_root="$WORK_DIR/iso-root"
rm -rf "$iso_root"
mkdir -p "$iso_root/boot" "$iso_root/EFI/BOOT" "$iso_root/third_party"
cp "$KERNEL_ELF" "$iso_root/boot/duckos.elf"
cp "$ROOT/boot/limine.conf" "$iso_root/limine.conf"
if ((${#LOADER_MENU_ARGS[@]} > 0)); then
    bash "$ROOT/boot/render-loader-menu.sh" --output "$iso_root/limine.conf" "${LOADER_MENU_ARGS[@]}"
fi
cp "$LIMINE_BIOS_SYS" "$iso_root/boot/limine-bios.sys"
cp "$LIMINE_BIOS_CD" "$iso_root/boot/limine-bios-cd.bin"
curl --fail --location --retry 3 --output \
    "$iso_root/third_party/Limine-COPYING.txt" "$LIMINE_COPYING_URL"

esp_image="$iso_root/boot/duckboot-esp.img"
dd if=/dev/zero of="$esp_image" bs=1M count="$ESP_SIZE_MIB" conv=fsync status=none
mkfs.vfat -F 32 -n DUCKBOOT "$esp_image" >/dev/null
mmd -i "$esp_image" ::/EFI
mmd -i "$esp_image" ::/EFI/BOOT
mmd -i "$esp_image" ::/boot
mcopy -i "$esp_image" "$WORK_DIR/BOOTX64.EFI" ::/EFI/BOOT/BOOTX64.EFI
mcopy -i "$esp_image" "$WORK_DIR/duckos.elf" ::/boot/duckos.elf
mcopy -i "$esp_image" "$ROOT/boot/duckboot.cfg" ::/boot/duckboot.cfg

if [[ -n "$PAYLOAD_DIR" ]]; then
    mkdir -p "$iso_root/duckos"
    cp -a "$PAYLOAD_DIR"/. "$iso_root/duckos/"
fi

mkdir -p "$OUTPUT_DIR"
rm -f "$OUTPUT"
echo "[4/6] Create hybrid ISO: Limine BIOS fallback + DuckBoot UEFI ESP"
xorriso -as mkisofs \
    -R -r -J -V DUCKOS_STAGE1 \
    -b boot/limine-bios-cd.bin \
    -no-emul-boot -boot-load-size 4 -boot-info-table \
    --efi-boot boot/duckboot-esp.img \
    -efi-boot-part --efi-boot-image --protective-msdos-label \
    "$iso_root" -o "$OUTPUT"
"$LIMINE_BIN" bios-install "$OUTPUT"
(cd "$OUTPUT_DIR" && sha256sum "$(basename -- "$OUTPUT")" > "$(basename -- "$OUTPUT").sha256")
echo "DuckOS ISO ready ($VOLUME_ID): $OUTPUT"
echo "Kernel ELF: $KERNEL_ELF"
cat "$OUTPUT.sha256"

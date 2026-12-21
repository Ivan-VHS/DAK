#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "$BASH_SOURCE")/.." && pwd)"
source "$ROOT/boot/limine-toolchain.lock"

WORK_DIR="/tmp/dak-boot-build"
TMP_ROOT="$(printenv TMPDIR || true)"
if [[ -n "$TMP_ROOT" ]]; then WORK_DIR="$TMP_ROOT/dakos-boot-build"; fi
OUTPUT="$ROOT/dist/Dak-Stage2-x86_64.iso"
PAYLOAD_DIR=""
VOLUME_ID="DAK_STAGE2"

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
        --volume-id)
            [[ $# -ge 2 ]] || { echo "missing value for --volume-id" >&2; exit 2; }
            VOLUME_ID="$2"; shift 2 ;;
        -h|--help)
            echo "Usage: boot/build-iso.sh [--work-dir DIR] [--output FILE] [--payload-dir DIR] [--volume-id LABEL]"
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
for tool in cmake ninja readelf curl tar sha256sum xorriso find make python3; do require_tool "$tool"; done

target="$(gcc -dumpmachine)"
case "$target" in
    x86_64-*|amd64-*) ;;
    *) echo "Dak Stage 2 VM targets x86_64; compiler target is: $target" >&2; exit 1 ;;
esac

[[ "$VOLUME_ID" =~ ^[A-Z0-9_]{1,32}$ ]] || { echo "volume id must use 1-32 uppercase letters, digits or underscores" >&2; exit 2; }
if [[ -n "$PAYLOAD_DIR" && ! -d "$PAYLOAD_DIR" ]]; then
    echo "payload directory does not exist: $PAYLOAD_DIR" >&2
    exit 2
fi

mkdir -p "$WORK_DIR/download" "$WORK_DIR/toolchain" "$WORK_DIR/objects" "$WORK_DIR/iso-root"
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

KERNEL_C_FLAGS=(
    -std=c11 -O2 -Wall -Wextra -Werror
    -ffreestanding -fno-stack-protector -fno-pic -fno-pie
    -fno-builtin -fno-asynchronous-unwind-tables -fno-unwind-tables
    -fno-omit-frame-pointer -m64 -mcmodel=kernel -mno-red-zone
    -mgeneral-regs-only
    -I "$ROOT/foundation"
    -I "$ROOT/kernel/core"
    -I "$ROOT/kernel/include"
    -I "$ROOT/kernel/arch/x86_64"
    -I "$ROOT/kernel/processor"
    -I "$ROOT/kernel/graphics"
    -I "$ROOT/third_party/limine-protocol"
    -I "$ROOT/native/kernel/src"
)

compile_kernel_c() {
    local source="$1"
    local object="$2"
    gcc "${KERNEL_C_FLAGS[@]}" -c "$ROOT/$source" -o "$WORK_DIR/objects/$object"
}

# The boot image has one explicit freestanding source graph. Keep this list
# aligned with the CMake-owned kernel target and never substitute host libraries.
compile_kernel_c kernel/boot/entry.c dak-entry.o
compile_kernel_c kernel/graphics/framebuffer_compositor.c framebuffer-compositor.o
compile_kernel_c foundation/boot_info.c boot-info.o
compile_kernel_c kernel/core/invariants.c kernel-invariants.o
compile_kernel_c kernel/power/power_manager.c power-manager.o
compile_kernel_c kernel/arch/x86_64/power_idle.c power-idle.o
compile_kernel_c kernel/resource/resource_manager.c resource-manager.o
compile_kernel_c kernel/firmware/firmware_inventory.c firmware-inventory.o
compile_kernel_c kernel/arch/x86_64/cpu.c cpu.o
compile_kernel_c foundation/frame_allocator.c frame-allocator.o
compile_kernel_c foundation/page_table.c page-table.o
compile_kernel_c foundation/idt.c idt.o
compile_kernel_c foundation/gdt_descriptor.c gdt-descriptor.o
compile_kernel_c foundation/rule_epoch.c rule-epoch.o
compile_kernel_c foundation/predictive_guard.c predictive-guard.o
compile_kernel_c kernel/arch/x86_64/interrupts.c interrupts.o
compile_kernel_c kernel/arch/x86_64/gdt.c gdt.o
compile_kernel_c kernel/arch/x86_64/paging.c paging.o
compile_kernel_c foundation/buddy_allocator.c buddy-allocator.o
compile_kernel_c kernel/processor/scheduler.c kernel-scheduler.o
compile_kernel_c kernel/arch/x86_64/context.c x86_64-context.o

gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie \
    -c "$ROOT/kernel/arch/x86_64/context.S" -o "$WORK_DIR/objects/x86_64-context-switch.o"
gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie \
    -c "$ROOT/kernel/arch/x86_64/exceptions.S" -o "$WORK_DIR/objects/exceptions.o"
gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie \
    -c "$ROOT/kernel/arch/x86_64/segments.S" -o "$WORK_DIR/objects/segments.o"

ld -nostdlib -static -z max-page-size=0x1000 \
    -T "$ROOT/kernel/linker.ld" \
    "$WORK_DIR/objects/dak-entry.o" \
    "$WORK_DIR/objects/framebuffer-compositor.o" \
    "$WORK_DIR/objects/boot-info.o" \
    "$WORK_DIR/objects/frame-allocator.o" \
    "$WORK_DIR/objects/page-table.o" \
    "$WORK_DIR/objects/kernel-invariants.o" \
    "$WORK_DIR/objects/power-manager.o" \
    "$WORK_DIR/objects/power-idle.o" \
    "$WORK_DIR/objects/resource-manager.o" \
    "$WORK_DIR/objects/firmware-inventory.o" \
    "$WORK_DIR/objects/cpu.o" \
    "$WORK_DIR/objects/idt.o" \
    "$WORK_DIR/objects/gdt-descriptor.o" \
    "$WORK_DIR/objects/rule-epoch.o" \
    "$WORK_DIR/objects/predictive-guard.o" \
    "$WORK_DIR/objects/interrupts.o" \
    "$WORK_DIR/objects/gdt.o" \
    "$WORK_DIR/objects/paging.o" \
    "$WORK_DIR/objects/buddy-allocator.o" \
    "$WORK_DIR/objects/kernel-scheduler.o" \
    "$WORK_DIR/objects/x86_64-context.o" \
    "$WORK_DIR/objects/x86_64-context-switch.o" \
    "$WORK_DIR/objects/exceptions.o" \
    "$WORK_DIR/objects/segments.o" \
    -o "$WORK_DIR/dak.elf"

readelf -h "$WORK_DIR/dak.elf" | grep -q 'Class:.*ELF64'
readelf -h "$WORK_DIR/dak.elf" | grep -q 'Machine:.*Advanced Micro Devices X86-64'
readelf -S "$WORK_DIR/dak.elf" | grep -q '\.limine_requests'
readelf -l "$WORK_DIR/dak.elf" | grep -q 'LOAD'

iso_root="$WORK_DIR/iso-root"
rm -rf "$iso_root"
mkdir -p "$iso_root/boot" "$iso_root/EFI/BOOT" "$iso_root/third_party"
cp "$WORK_DIR/dak.elf" "$iso_root/boot/dak.elf"
cp "$ROOT/boot/limine.conf" "$iso_root/limine.conf"
if ((${#LOADER_MENU_ARGS[@]} > 0)); then
    bash "$ROOT/boot/render-loader-menu.sh" --output "$iso_root/limine.conf" "${LOADER_MENU_ARGS[@]}"
fi
cp "$LIMINE_BIOS_SYS" "$iso_root/boot/limine-bios.sys"
cp "$LIMINE_BIOS_CD" "$iso_root/boot/limine-bios-cd.bin"

# Assemble a predictable early-userspace root. Mount points are present in
# the CPIO tree, but Stage 1 does not mount or execute this image yet.
initramfs_root="$WORK_DIR/initramfs-root"
rm -rf "$initramfs_root"
mkdir -p "$initramfs_root"/{bin,sbin,etc,dev,proc,sys,run,tmp,var/log,home,root,usr/bin,usr/sbin}
cp -a "$ROOT/native/initramfs/root/." "$initramfs_root/"
find "$initramfs_root" -type d -exec chmod 0755 {} +
chmod 1777 "$initramfs_root/tmp"
chmod 0755 "$initramfs_root/init"

if [[ -n "${BUSYBOX_STATIC:-}" ]]; then
    [[ -f "$BUSYBOX_STATIC" ]] || {
        echo "BUSYBOX_STATIC does not name an existing file" >&2
        exit 2
    }
    readelf -h "$BUSYBOX_STATIC" | grep -q 'Class:.*ELF64'
    readelf -h "$BUSYBOX_STATIC" | grep -q 'Machine:.*Advanced Micro Devices X86-64'
    if readelf -l "$BUSYBOX_STATIC" | grep -q 'INTERP'; then
        echo "BUSYBOX_STATIC must be a static x86_64 executable" >&2
        exit 2
    fi
    install -D -m 0755 "$BUSYBOX_STATIC" "$initramfs_root/bin/busybox"
    ln -sfn busybox "$initramfs_root/bin/sh"
fi

python3 "$ROOT/native/initramfs/mkinitramfs.py" \
    --root "$initramfs_root" \
    --output "$WORK_DIR/initramfs.cpio"
[[ -s "$WORK_DIR/initramfs.cpio" ]] || {
    echo "initramfs generator produced an empty archive" >&2
    exit 1
}
cp "$WORK_DIR/initramfs.cpio" "$iso_root/boot/initramfs.cpio"

curl --fail --location --retry 3 --output \
    "$iso_root/third_party/Limine-COPYING.txt" "$LIMINE_COPYING_URL"

if [[ -n "$PAYLOAD_DIR" ]]; then
    mkdir -p "$iso_root/dak"
    cp -a "$PAYLOAD_DIR"/. "$iso_root/dak/"
fi

rm -f "$OUTPUT"
echo "[4/6] Create hybrid ISO: Limine BIOS fallback + DAKBoot UEFI ESP"
xorriso -as mkisofs \
    -R -r -J -V "$VOLUME_ID" \
    -b boot/limine-bios-cd.bin \
    -no-emul-boot -boot-load-size 4 -boot-info-table \
    --efi-boot boot/dakboot-esp.img \
    -efi-boot-part --efi-boot-image --protective-msdos-label \
    "$iso_root" -o "$OUTPUT"
"$LIMINE_BIN" bios-install "$OUTPUT"
(cd "$OUTPUT_DIR" && sha256sum "$(basename -- "$OUTPUT")" > "$(basename -- "$OUTPUT").sha256")
echo "DAK ISO ready ($VOLUME_ID): $OUTPUT"
echo "Kernel ELF: $WORK_DIR/dak.elf"
cat "$OUTPUT.sha256"

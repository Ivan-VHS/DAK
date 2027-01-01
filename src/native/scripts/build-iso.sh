#!/usr/bin/env bash
set -Eeuo pipefail

NATIVE_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO_ROOT="$(cd "$NATIVE_ROOT/.." && pwd)"
BUILD_ROOT="$REPO_ROOT/build/native"
STAGING="$BUILD_ROOT/iso-root"
WORK_ROOT="$(mktemp -d /tmp/duckos-iso.XXXXXX)"
trap 'rm -rf "$WORK_ROOT"' EXIT

LIMINE_DIR="${LIMINE_DIR:-}"
LIMINE_TOOL="${LIMINE_TOOL:-}"
BUSYBOX_STATIC="${BUSYBOX_STATIC:-}"
ISO_PATH="${ISO_PATH:-$BUILD_ROOT/DuckOS-x86_64.iso}"

if [[ -z "${SOURCE_DATE_EPOCH:-}" ]]; then
    SOURCE_DATE_EPOCH="$(git -C "$REPO_ROOT" log -1 --format=%ct 2>/dev/null || printf '0')"
fi
[[ "$SOURCE_DATE_EPOCH" =~ ^[0-9]+$ ]] || {
    echo "build-iso: SOURCE_DATE_EPOCH must be a non-negative integer" >&2
    exit 1
}
export SOURCE_DATE_EPOCH TZ=UTC LC_ALL=C

if [[ -z "$LIMINE_DIR" ]]; then
    echo "build-iso: set LIMINE_DIR to the directory containing Limine boot assets" >&2
    exit 1
fi

for tool in make python3 xorriso readelf nm; do
    command -v "$tool" >/dev/null 2>&1 || {
        echo "build-iso: missing required tool: $tool" >&2
        exit 1
    }
done

if [[ -z "$LIMINE_TOOL" ]]; then
    LIMINE_TOOL="$(command -v limine || true)"
fi
if [[ -z "$LIMINE_TOOL" && -x "$LIMINE_DIR/../bin/limine" ]]; then
    LIMINE_TOOL="$LIMINE_DIR/../bin/limine"
fi
if [[ -z "$LIMINE_TOOL" || ! -x "$LIMINE_TOOL" ]]; then
    echo "build-iso: install the Limine host utility or set LIMINE_TOOL" >&2
    exit 1
fi

EFI_BINARY="$LIMINE_DIR/BOOTX64.EFI"
if [[ ! -f "$EFI_BINARY" ]]; then
    EFI_BINARY="$LIMINE_DIR/EFI/BOOT/BOOTX64.EFI"
fi

for asset in \
    "$LIMINE_DIR/limine-bios.sys" \
    "$LIMINE_DIR/limine-bios-cd.bin" \
    "$LIMINE_DIR/limine-uefi-cd.bin" \
    "$EFI_BINARY"; do
    [[ -f "$asset" ]] || {
        echo "build-iso: missing Limine asset: $asset" >&2
        exit 1
    }
done

if [[ -z "${REAPER_C:-}" || ! -x "${REAPER_C}" ]]; then
    echo "build-iso: REAPER_C must point to the built native Reaper compiler" >&2
    exit 1
fi
if [[ -z "${REAPER_OSABI_TOOL:-}" || ! -x "${REAPER_OSABI_TOOL}" ]]; then
    echo "build-iso: REAPER_OSABI_TOOL must point to the native Reaper DAK ELF marker" >&2
    exit 1
fi
make -C "$NATIVE_ROOT/kernel" CC=clang LD=ld.lld \
    REAPER_C="${REAPER_C}" REAPER_OSABI_TOOL="${REAPER_OSABI_TOOL}"

KERNEL_ELF="$NATIVE_ROOT/kernel/build/kernel.elf"
"${REAPER_OSABI_TOOL}" "$KERNEL_ELF"
readelf -h "$KERNEL_ELF" | grep -q 'ELF64'
kernel_osabi="$(od -An -tu1 -j7 -N1 "$KERNEL_ELF" | tr -d '[:space:]')"
[[ "$kernel_osabi" == "213" ]] || {
    echo "build-iso: final kernel EI_OSABI must be DAK (0xD5), got $kernel_osabi" >&2
    exit 1
}
readelf -S "$KERNEL_ELF" | grep -Fq '.limine_requests'
readelf -S "$KERNEL_ELF" | grep -Fq '.note.dak.abi'
readelf -l "$KERNEL_ELF" | grep -q 'NOTE'
nm -g --defined-only "$KERNEL_ELF" | grep -q 'reaper_kernel_stage0$'
if [[ -n "$(nm -u "$KERNEL_ELF")" ]]; then
    echo "build-iso: final kernel ELF has unresolved symbols" >&2
    nm -u "$KERNEL_ELF" >&2
    exit 1
fi
mkdir -p "$BUILD_ROOT" "$STAGING/boot/EFI/BOOT"
install -m 0644 "$NATIVE_ROOT/kernel/build/kernel.elf" "$STAGING/boot/kernel.elf"
install -m 0644 "$LIMINE_DIR/limine-bios.sys" "$STAGING/boot/limine-bios.sys"
install -m 0644 "$LIMINE_DIR/limine-bios-cd.bin" "$STAGING/boot/limine-bios-cd.bin"
install -m 0644 "$LIMINE_DIR/limine-uefi-cd.bin" "$STAGING/boot/limine-uefi-cd.bin"
install -m 0644 "$EFI_BINARY" "$STAGING/boot/EFI/BOOT/BOOTX64.EFI"
install -m 0644 "$NATIVE_ROOT/boot/limine.conf" "$STAGING/limine.conf"

INITRAMFS_ROOT="$WORK_ROOT/initramfs"
mkdir -p "$INITRAMFS_ROOT"
cp -a "$NATIVE_ROOT/initramfs/root/." "$INITRAMFS_ROOT/"

if [[ -n "$BUSYBOX_STATIC" ]]; then
    [[ -f "$BUSYBOX_STATIC" ]] || {
        echo "build-iso: BUSYBOX_STATIC does not name a file" >&2
        exit 1
    }
    mkdir -p "$INITRAMFS_ROOT/bin"
    install -m 0755 "$BUSYBOX_STATIC" "$INITRAMFS_ROOT/bin/busybox"
    ln -sfn busybox "$INITRAMFS_ROOT/bin/sh"
fi

python3 "$NATIVE_ROOT/initramfs/mkinitramfs.py" \
    --root "$INITRAMFS_ROOT" \
    --output "$STAGING/boot/initramfs.cpio"

# Normalize metadata so xorriso sees a stable input tree on repeated builds.
find "$STAGING" -type d -exec chmod 0755 {} +
find "$STAGING" -type f -exec chmod 0644 {} +
find "$STAGING" -exec touch -h -d "@$SOURCE_DATE_EPOCH" {} +

mkdir -p "$(dirname "$ISO_PATH")"
rm -f "$ISO_PATH"

xorriso -as mkisofs \
    -R -r -J -V DUCKOS_BOOT \
    -b boot/limine-bios-cd.bin \
    -no-emul-boot -boot-load-size 4 -boot-info-table \
    --efi-boot boot/limine-uefi-cd.bin \
    -efi-boot-part --efi-boot-image --protective-msdos-label \
    "$STAGING" -o "$ISO_PATH"

"$LIMINE_TOOL" bios-install "$ISO_PATH"

[[ -s "$ISO_PATH" ]] || {
    echo "build-iso: xorriso did not produce a non-empty ISO" >&2
    exit 1
}
printf 'created %s (%s bytes; SOURCE_DATE_EPOCH=%s)\n' \
    "$ISO_PATH" "$(stat -c '%s' "$ISO_PATH")" "$SOURCE_DATE_EPOCH"


rm -rf "$STAGING"
mkdir -p "$BUILD_ROOT" "$STAGING/boot/EFI/BOOT"
install -m 0644 "$NATIVE_ROOT/kernel/build/kernel.elf" "$STAGING/boot/kernel.elf"
install -m 0644 "$LIMINE_DIR/limine-bios.sys" "$STAGING/boot/limine-bios.sys"
install -m 0644 "$LIMINE_DIR/limine-bios-cd.bin" "$STAGING/boot/limine-bios-cd.bin"
install -m 0644 "$LIMINE_DIR/limine-uefi-cd.bin" "$STAGING/boot/limine-uefi-cd.bin"
install -m 0644 "$EFI_BINARY" "$STAGING/boot/EFI/BOOT/BOOTX64.EFI"
install -m 0644 "$NATIVE_ROOT/boot/limine.conf" "$STAGING/limine.conf"

INITRAMFS_ROOT="$WORK_ROOT/initramfs"
mkdir -p "$INITRAMFS_ROOT"
cp -a "$NATIVE_ROOT/initramfs/root/." "$INITRAMFS_ROOT/"

if [[ -n "$BUSYBOX_STATIC" ]]; then
    [[ -f "$BUSYBOX_STATIC" ]] || {
        echo "build-iso: BUSYBOX_STATIC does not name a file" >&2
        exit 1
    }
    mkdir -p "$INITRAMFS_ROOT/bin"
    install -m 0755 "$BUSYBOX_STATIC" "$INITRAMFS_ROOT/bin/busybox"
    ln -sfn busybox "$INITRAMFS_ROOT/bin/sh"
fi

python3 "$NATIVE_ROOT/initramfs/mkinitramfs.py" \
    --root "$INITRAMFS_ROOT" \
    --output "$STAGING/boot/initramfs.cpio"

# Normalize metadata so xorriso sees a stable input tree on repeated builds.
find "$STAGING" -type d -exec chmod 0755 {} +
find "$STAGING" -type f -exec chmod 0644 {} +
find "$STAGING" -exec touch -h -d "@$SOURCE_DATE_EPOCH" {} +

mkdir -p "$(dirname "$ISO_PATH")"
rm -f "$ISO_PATH"

xorriso -as mkisofs \
    -R -r -J -V DUCKOS_BOOT \
    -b boot/limine-bios-cd.bin \
    -no-emul-boot -boot-load-size 4 -boot-info-table \
    --efi-boot boot/limine-uefi-cd.bin \
    -efi-boot-part --efi-boot-image --protective-msdos-label \
    "$STAGING" -o "$ISO_PATH"

"$LIMINE_TOOL" bios-install "$ISO_PATH"

[[ -s "$ISO_PATH" ]] || {
    echo "build-iso: xorriso did not produce a non-empty ISO" >&2
    exit 1
}
printf 'created %s (%s bytes; SOURCE_DATE_EPOCH=%s)\n' \
    "$ISO_PATH" "$(stat -c '%s' "$ISO_PATH")" "$SOURCE_DATE_EPOCH"

#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "$BASH_SOURCE")/.." && pwd)"
source "$ROOT/boot/limine-toolchain.lock"

WORK_DIR="/tmp/DAK-boot-build"
TMP_ROOT="$(printenv TMPDIR || true)"
if [[ -n "$TMP_ROOT" ]]; then WORK_DIR="$TMP_ROOT/DAK-boot-build"; fi
OUTPUT="$ROOT/dist/DAK-Stage1-x86_64.iso"
PAYLOAD_DIR=""
VOLUME_ID="DAK_STAGE1"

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
for tool in cmake ninja readelf curl tar sha256sum xorriso find make mkfs.fat mmd mcopy; do require_tool "$tool"; done

target="$(gcc -dumpmachine)"
case "$target" in
    x86_64-*|amd64-*) ;;
    *) echo "DAK stage-1 targets x86_64; compiler target is: $target" >&2; exit 1 ;;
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
LIMINE_EFI="$(find_one BOOTX64.EFI)"

KERNEL_C_FLAGS=(
    -std=c11 -O2 -Wall -Wextra -Werror
    # Prevent host libc fortify wrappers in the freestanding kernel image.
    -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0
    -ffreestanding -fno-stack-protector -fno-pic -fno-pie
    -fno-builtin -fno-asynchronous-unwind-tables -fno-unwind-tables
    -fno-omit-frame-pointer -m64 -mcmodel=kernel -mno-red-zone
    -mgeneral-regs-only
    -I "$ROOT/foundation"
    -I "$ROOT/kernel/core"
    -I "$ROOT/kernel/arch/x86_64"
    -I "$ROOT/kernel/graphics"
    -I "$ROOT/kernel/drivers"
    -I "$ROOT/third_party/limine-protocol"
    -I "$ROOT/native/processor_control/include"
    -I "$ROOT/kernel/processor"
)

compile_kernel_c() {
    local source="$1"
    local object="$2"
    gcc "${KERNEL_C_FLAGS[@]}" -c "$ROOT/$source" -o "$WORK_DIR/objects/$object"
}

# The boot image has one explicit freestanding source graph. Keep this list
# aligned with the CMake-owned kernel target and never substitute host libraries.
compile_kernel_c kernel/boot/entry.c dakos-entry.o
compile_kernel_c kernel/drivers/device.c driver-device.o
compile_kernel_c kernel/drivers/platform_arch.c driver-platform-arch.o
compile_kernel_c kernel/drivers/driver_package.c driver-package.o
compile_kernel_c kernel/drivers/device_classes.c driver-device-classes.o
compile_kernel_c kernel/drivers/firmware_inventory.c driver-firmware-inventory.o
compile_kernel_c kernel/drivers/hw_resources.c driver-hw-resources.o
compile_kernel_c kernel/drivers/acpi_mcfg.c driver-acpi-mcfg.o
compile_kernel_c kernel/drivers/acpi_madt.c driver-acpi-madt.o
compile_kernel_c kernel/drivers/pci.c driver-pci.o
compile_kernel_c kernel/drivers/pci_x86_64.c driver-pci-x86_64.o
compile_kernel_c kernel/graphics/framebuffer_compositor.c framebuffer-compositor.o
compile_kernel_c kernel/graphics/mora_kernel_shell.c mora-kernel-shell.o
compile_kernel_c kernel/console/text_console.c text-console.o
compile_kernel_c kernel/console/framebuffer_console.c framebuffer-console.o
compile_kernel_c foundation/boot_info.c boot-info.o
compile_kernel_c kernel/src/string.c freestanding-string.o
compile_kernel_c kernel/core/invariants.c kernel-invariants.o
compile_kernel_c kernel/core/capability_ledger.c capability-ledger.o
compile_kernel_c kernel/net/netstack.c netstack.o
compile_kernel_c kernel/net/udp_sockets.c udp-sockets.o
compile_kernel_c kernel/net/firewall.c net-firewall.o
compile_kernel_c kernel/net/firewall_control.c net-firewall-control.o
compile_kernel_c kernel/net/firewall_system.c net-firewall-system.o
compile_kernel_c foundation/event_journal.c event-journal.o
compile_kernel_c foundation/fault_guard.c fault-guard.o
compile_kernel_c foundation/frame_allocator.c frame-allocator.o
compile_kernel_c foundation/page_table.c page-table.o
compile_kernel_c foundation/dak_address_fabric.c dak-address-fabric.o
compile_kernel_c kernel/arch/x86_64/address_space.c address-space.o
compile_kernel_c foundation/idt.c idt.o
compile_kernel_c foundation/gdt_descriptor.c gdt-descriptor.o
compile_kernel_c foundation/rule_epoch.c rule-epoch.o
compile_kernel_c foundation/predictive_guard.c predictive-guard.o
compile_kernel_c kernel/arch/common/cpu_model.c cpu-model.o
compile_kernel_c kernel/arch/common/arch_hal.c arch-hal.o
compile_kernel_c kernel/arch/x86_64/cpu.c x86-cpu.o
compile_kernel_c kernel/arch/x86_64/interrupts.c interrupts.o
compile_kernel_c kernel/arch/x86_64/gdt.c gdt.o
compile_kernel_c kernel/arch/x86_64/paging.c paging.o
compile_kernel_c native/processor_control/processor_control.c processor-control.o
compile_kernel_c native/processor_control/power_runtime.c processor-power-runtime.o
compile_kernel_c kernel/processor/x86_64_power_discovery.c x86-power-discovery.o

# Build a separate ELF64 Ring 3 smoke image and embed it as read-only kernel data.
gcc -m64 -ffreestanding -fno-pic -fno-pie -mno-red-zone -c "$ROOT/boot/user/dabi64_smoke.S" -o "$WORK_DIR/objects/dabi64-smoke.o"
ld -nostdlib -static -z max-page-size=0x1000 -T "$ROOT/boot/user/dabi64_smoke.ld" "$WORK_DIR/objects/dabi64-smoke.o" -o "$WORK_DIR/dabi64-smoke.elf"
readelf -h "$WORK_DIR/dabi64-smoke.elf" | grep -q 'Type:.*EXEC'
readelf -h "$WORK_DIR/dabi64-smoke.elf" | grep -q 'Machine:.*Advanced Micro Devices X86-64'
readelf -l "$WORK_DIR/dabi64-smoke.elf" | grep -q 'LOAD'

embed_source="$WORK_DIR/objects/dabi64-smoke-embed.S"
cat > "$embed_source" <<EOF
.section .rodata
.balign 16
.global dak_dabi64_smoke_start
.global dak_dabi64_smoke_end
.type dak_dabi64_smoke_start, @object
dak_dabi64_smoke_start:
.incbin "$WORK_DIR/dabi64-smoke.elf"
dak_dabi64_smoke_end:
.size dak_dabi64_smoke_start, dak_dabi64_smoke_end - dak_dabi64_smoke_start
.section .note.GNU-stack,"",@progbits
EOF
gcc -m64 -c "$embed_source" -o "$WORK_DIR/objects/dabi64-smoke-embedded.o"

gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie -c "$ROOT/kernel/arch/x86_64/dabi64_syscall.S" -o "$WORK_DIR/objects/dabi64-syscall.o"
gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie -c "$ROOT/kernel/arch/x86_64/user_entry.S" -o "$WORK_DIR/objects/user-entry.o"
gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie \
    -c "$ROOT/kernel/arch/x86_64/exceptions.S" -o "$WORK_DIR/objects/exceptions.o"
gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie \
    -c "$ROOT/kernel/arch/x86_64/segments.S" -o "$WORK_DIR/objects/segments.o"
gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie \
    -c "$ROOT/kernel/arch/x86_64/dabi64_syscall.S" -o "$WORK_DIR/objects/dabi64-syscall.o"
gcc -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie \
    -c "$ROOT/kernel/arch/x86_64/user_entry.S" -o "$WORK_DIR/objects/user-entry.o"

# Build a freestanding user ELF with one RX PT_LOAD. Requests and result memory
# live on the mapped user stack, so the probe does not need a writable text page.
gcc -m64 -fno-pic -fno-pie -c "$ROOT/boot/user/dabi64_smoke.S" \
    -o "$WORK_DIR/objects/dabi64-smoke-user.o"
ld -nostdlib -static -z max-page-size=0x1000 \
    -T "$ROOT/boot/user/dabi64_smoke.ld" \
    "$WORK_DIR/objects/dabi64-smoke-user.o" -o "$WORK_DIR/dabi64-smoke.elf"
(
    cd "$WORK_DIR"
    ld -r -b binary dabi64-smoke.elf -o "$WORK_DIR/objects/dabi64-smoke-image.o"
)

ld -nostdlib -static -z max-page-size=0x1000 \
    -T "$ROOT/kernel/linker.ld" \
    "$WORK_DIR/objects/dakos-entry.o" \
    "$WORK_DIR/objects/driver-device.o" \
    "$WORK_DIR/objects/driver-platform-arch.o" \
    "$WORK_DIR/objects/driver-package.o" \
    "$WORK_DIR/objects/driver-device-classes.o" \
    "$WORK_DIR/objects/driver-firmware-inventory.o" \
    "$WORK_DIR/objects/driver-hw-resources.o" \
    "$WORK_DIR/objects/driver-acpi-mcfg.o" \
    "$WORK_DIR/objects/driver-acpi-madt.o" \
    "$WORK_DIR/objects/driver-pci.o" \
    "$WORK_DIR/objects/driver-pci-x86_64.o" \
    "$WORK_DIR/objects/framebuffer-compositor.o" \
    "$WORK_DIR/objects/mora-kernel-shell.o" \
    "$WORK_DIR/objects/text-console.o" \
    "$WORK_DIR/objects/framebuffer-console.o" \
    "$WORK_DIR/objects/boot-info.o" \
    "$WORK_DIR/objects/freestanding-string.o" \
    "$WORK_DIR/objects/frame-allocator.o" \
    "$WORK_DIR/objects/page-table.o" \
    "$WORK_DIR/objects/dak-address-fabric.o" \
    "$WORK_DIR/objects/address-space.o" \
    "$WORK_DIR/objects/kernel-invariants.o" \
    "$WORK_DIR/objects/cpu-model.o" \
    "$WORK_DIR/objects/arch-hal.o" \
    "$WORK_DIR/objects/x86-cpu.o" \
    "$WORK_DIR/objects/capability-ledger.o" \
    "$WORK_DIR/objects/netstack.o" \
    "$WORK_DIR/objects/udp-sockets.o" \
    "$WORK_DIR/objects/net-firewall.o" \
    "$WORK_DIR/objects/net-firewall-control.o" \
    "$WORK_DIR/objects/net-firewall-system.o" \
    "$WORK_DIR/objects/event-journal.o" \
    "$WORK_DIR/objects/platform-native.o" \
    "$WORK_DIR/objects/platform-authority.o" \
    "$WORK_DIR/objects/service-registry.o" \
    "$WORK_DIR/objects/config-store.o" \
    "$WORK_DIR/objects/reaper-system.o" \
    "$WORK_DIR/objects/reaper-dabi64.o" \
    "$WORK_DIR/objects/reaper-dabi64-platform.o" \
    "$WORK_DIR/objects/idt.o" \
    "$WORK_DIR/objects/gdt-descriptor.o" \
    "$WORK_DIR/objects/rule-epoch.o" \
    "$WORK_DIR/objects/predictive-guard.o" \
    "$WORK_DIR/objects/interrupts.o" \
    "$WORK_DIR/objects/gdt.o" \
    "$WORK_DIR/objects/paging.o" \
    "$WORK_DIR/objects/processor-control.o" \
    "$WORK_DIR/objects/processor-power-runtime.o" \
    "$WORK_DIR/objects/x86-power-discovery.o" \
    "$WORK_DIR/objects/exceptions.o" \
    -o "$WORK_DIR/DAK.elf"

readelf -h "$WORK_DIR/DAK.elf" | grep -q 'Class:.*ELF64'
readelf -h "$WORK_DIR/DAK.elf" | grep -q 'Machine:.*Advanced Micro Devices X86-64'
readelf -S "$WORK_DIR/DAK.elf" | grep -q '\.limine_requests'
readelf -l "$WORK_DIR/DAK.elf" | grep -q 'LOAD'

iso_root="$WORK_DIR/iso-root"
rm -rf "$iso_root"
mkdir -p "$iso_root/boot" "$iso_root/EFI/BOOT" "$iso_root/third_party"
cp "$WORK_DIR/DAK.elf" "$iso_root/boot/DAK.elf"
cp "$ROOT/boot/limine.conf" "$iso_root/limine.conf"
if ((${#LOADER_MENU_ARGS[@]} > 0)); then
    bash "$ROOT/boot/render-loader-menu.sh" --output "$iso_root/limine.conf" "${LOADER_MENU_ARGS[@]}"
fi
cp "$LIMINE_BIOS_SYS" "$iso_root/boot/limine-bios.sys"
cp "$LIMINE_BIOS_CD" "$iso_root/boot/limine-bios-cd.bin"
cp "$LIMINE_EFI" "$iso_root/EFI/BOOT/BOOTX64.EFI"

# Build a FAT32 EFI System Partition with the fallback loader, config and kernel.
esp_image="$iso_root/boot/duckboot-esp.img"
truncate -s 64M "$esp_image"
mkfs.fat -F 32 -n DAK_EFI "$esp_image" >/dev/null
mmd -i "$esp_image" ::/EFI
mmd -i "$esp_image" ::/EFI/BOOT
mmd -i "$esp_image" ::/boot
mcopy -i "$esp_image" "$LIMINE_EFI" ::/EFI/BOOT/BOOTX64.EFI
mcopy -i "$esp_image" "$iso_root/limine.conf" ::/limine.conf
mcopy -i "$esp_image" "$iso_root/boot/dak.elf" ::/boot/dak.elf
curl --fail --location --retry 3 --output \
    "$iso_root/third_party/Limine-COPYING.txt" "$LIMINE_COPYING_URL"

if [[ -n "$PAYLOAD_DIR" ]]; then
    mkdir -p "$iso_root/DAK"
    cp -a "$PAYLOAD_DIR"/. "$iso_root/DAK/"
fi

rm -f "$OUTPUT"
echo "[4/6] Create hybrid ISO: Limine BIOS fallback + DAKBoot UEFI ESP"
xorriso -as mkisofs \
    -R -r -J -V "$VOLUME_ID" \
    -b boot/limine-bios-cd.bin \
    -no-emul-boot -boot-load-size 4 -boot-info-table \
    --efi-boot boot/duckboot-esp.img \
    -efi-boot-part --efi-boot-image --protective-msdos-label \
    "$iso_root" -o "$OUTPUT"
"$LIMINE_BIN" bios-install "$OUTPUT"
(cd "$OUTPUT_DIR" && sha256sum "$(basename -- "$OUTPUT")" > "$(basename -- "$OUTPUT").sha256")
echo "DAK ISO ready ($VOLUME_ID): $OUTPUT"
echo "Kernel ELF: $WORK_DIR/DAK.elf"
cat "$OUTPUT.sha256"

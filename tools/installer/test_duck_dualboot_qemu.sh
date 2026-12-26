#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
ISO=""
WORK_DIR="$ROOT/build/duck-qemu"
OVMF_CODE=""
OVMF_VARS=""
QEMU="${QEMU_SYSTEM_X86_64:-qemu-system-x86_64}"
TIMEOUT="${DUCK_QEMU_TIMEOUT:-1800}"

while (($#)); do
    case "$1" in
        --iso) ISO="$2"; shift 2 ;;
        --work-dir) WORK_DIR="$2"; shift 2 ;;
        --ovmf-code) OVMF_CODE="$2"; shift 2 ;;
        --ovmf-vars) OVMF_VARS="$2"; shift 2 ;;
        --qemu) QEMU="$2"; shift 2 ;;
        --timeout) TIMEOUT="$2"; shift 2 ;;
        -h|--help)
            echo "Usage: test_duck_dualboot_qemu.sh --iso FILE --ovmf-code FILE --ovmf-vars FILE [--work-dir DIR]"
            exit 0 ;;
        *) echo "unknown argument: $1" >&2; exit 2 ;;
    esac
done

[[ -s "$ISO" ]] || { echo "Live ISO missing: $ISO" >&2; exit 2; }
[[ -f "$OVMF_CODE" ]] || { echo "OVMF CODE missing: $OVMF_CODE" >&2; exit 2; }
[[ -f "$OVMF_VARS" ]] || { echo "OVMF VARS missing: $OVMF_VARS" >&2; exit 2; }

require_tool() {
    command -v "$1" >/dev/null 2>&1 || {
        echo "required QEMU test tool missing: $1" >&2
        exit 1
    }
}
for tool in "$QEMU" qemu-img sgdisk losetup udevadm mkfs.vfat mkfs.ext4 mkfs.ntfs mount umount grep awk cmp sha256sum; do
    require_tool "$tool"
done
if [[ "$(id -u)" -ne 0 ]]; then
    echo "QEMU tests need root for loop devices and filesystem setup (use sudo)" >&2
    exit 1
fi

mkdir -p "$WORK_DIR"
WORK_DIR="$(cd "$WORK_DIR" && pwd)"
case "$WORK_DIR/" in
    "$PWD/"*) ;;
    *) echo "refusing to remove QEMU work directory outside workspace: $WORK_DIR" >&2; exit 2 ;;
esac
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"

TARGET=""
BACKUP=""
TARGET_LOOP=""
BACKUP_LOOP=""
ESP_MOUNT=""
ROOT_MOUNT=""
BACKUP_MOUNT=""

cleanup() {
    set +e
    [[ -n "$ESP_MOUNT" ]] && mountpoint -q "$ESP_MOUNT" && umount "$ESP_MOUNT"
    [[ -n "$ROOT_MOUNT" ]] && mountpoint -q "$ROOT_MOUNT" && umount "$ROOT_MOUNT"
    [[ -n "$BACKUP_MOUNT" ]] && mountpoint -q "$BACKUP_MOUNT" && umount "$BACKUP_MOUNT"
    [[ -n "$TARGET_LOOP" ]] && losetup -d "$TARGET_LOOP"
    [[ -n "$BACKUP_LOOP" ]] && losetup -d "$BACKUP_LOOP"
}
trap cleanup EXIT

partition_rows() {
    sgdisk --print "$1" | awk '/^[[:space:]]*[0-9]+[[:space:]]/ { print $1, $2, $3, $4, $5, $6 }'
}

make_target_disk() {
    local firmware="$1" mode="$2"
    TARGET="$WORK_DIR/target-${firmware}-${mode}.raw"
    qemu-img create -f raw "$TARGET" 32G >/dev/null
    if [[ "$firmware" == "uefi" ]]; then
        sgdisk --clear \
            --new=1:2048:+512M --typecode=1:EF00 --change-name=1:EFI-SYSTEM \
            --new=2:0:+8G --typecode=2:0700 --change-name=2:WINDOWS "$TARGET" >/dev/null
    else
        sgdisk --clear \
            --new=1:2048:+2M --typecode=1:EF02 --change-name=1:BIOS-BOOT \
            --new=2:0:+8G --typecode=2:8300 --change-name=2:DEBIAN-ROOT "$TARGET" >/dev/null
    fi
    sgdisk --verify "$TARGET" >/dev/null
    TARGET_LOOP="$(losetup --find --show --partscan "$TARGET")"
    udevadm settle
    if [[ "$firmware" == "uefi" ]]; then
        mkfs.vfat -F 32 -n DUCK_EFI "${TARGET_LOOP}p1" >/dev/null
        mkfs.ntfs -F -L WINDOWS "${TARGET_LOOP}p2" >/dev/null
        ESP_MOUNT="$WORK_DIR/esp"
        mkdir -p "$ESP_MOUNT"
        mount "${TARGET_LOOP}p1" "$ESP_MOUNT"
        mkdir -p "$ESP_MOUNT/EFI/Microsoft/Boot"
        printf 'MZ-DUCK-QEMU-WINDOWS-BOOT-MANAGER\n' > "$ESP_MOUNT/EFI/Microsoft/Boot/bootmgfw.efi"
        sha256sum "$ESP_MOUNT/EFI/Microsoft/Boot/bootmgfw.efi" | awk '{print $1}' > "$WORK_DIR/windows-loader.sha256"
        umount "$ESP_MOUNT"
        ESP_MOUNT=""
    else
        mkfs.ext4 -F -L EXISTING_LINUX "${TARGET_LOOP}p2" >/dev/null
        ROOT_MOUNT="$WORK_DIR/existing-root"
        mkdir -p "$ROOT_MOUNT"
        mount "${TARGET_LOOP}p2" "$ROOT_MOUNT"
        mkdir -p "$ROOT_MOUNT/etc" "$ROOT_MOUNT/boot/grub"
        cat > "$ROOT_MOUNT/etc/os-release" <<'EOF'
NAME="Duck QEMU Existing Linux"
PRETTY_NAME="Duck QEMU Existing Linux"
ID=duck-qemu-existing
EOF
        printf "set timeout=0\n" > "$ROOT_MOUNT/boot/grub/grub.cfg"
        umount "$ROOT_MOUNT"
        ROOT_MOUNT=""
    fi
    losetup -d "$TARGET_LOOP"
    TARGET_LOOP=""
    udevadm settle
}

make_backup_disk() {
    local firmware="$1" mode="$2"
    BACKUP="$WORK_DIR/backup-${firmware}-${mode}.raw"
    qemu-img create -f raw "$BACKUP" 2G >/dev/null
    BACKUP_LOOP="$(losetup --find --show --partscan "$BACKUP")"
    sgdisk --clear --new=1:2048:0 --typecode=1:8300 --change-name=1:TEST-BACKUP "$BACKUP" >/dev/null
    losetup -d "$BACKUP_LOOP"
    BACKUP_LOOP="$(losetup --find --show --partscan "$BACKUP")"
    udevadm settle
    mkfs.ext4 -F -L DUCK_QEMU_TEST "${BACKUP_LOOP}p1" >/dev/null
    BACKUP_MOUNT="$WORK_DIR/backup-mount"
    mkdir -p "$BACKUP_MOUNT"
    mount "${BACKUP_LOOP}p1" "$BACKUP_MOUNT"
    printf '%s\n' "$mode" > "$BACKUP_MOUNT/mode"
    sync
    umount "$BACKUP_MOUNT"
    BACKUP_MOUNT=""
    losetup -d "$BACKUP_LOOP"
    BACKUP_LOOP=""
    udevadm settle
}

wait_for_marker() {
    local log="$1" marker="$2" pid="$3" timeout="$4"
    local elapsed=0
    while (( elapsed < timeout )); do
        if grep -Fq "$marker" "$log" 2>/dev/null; then return 0; fi
        if ! kill -0 "$pid" 2>/dev/null; then
            wait "$pid" || true
            if grep -Fq "$marker" "$log" 2>/dev/null; then return 0; fi
            echo "QEMU exited before marker: $marker" >&2
            cat "$log" >&2 || true
            return 1
        fi
        sleep 2
        elapsed=$((elapsed + 2))
    done
    echo "Timed out waiting for $marker" >&2
    cat "$log" >&2 || true
    kill "$pid" 2>/dev/null || true
    wait "$pid" || true
    return 1
}

build_qemu_args() {
    local firmware="$1" log="$2" vars="$3" with_live="$4"
    QEMU_ARGS=(
        -machine q35,accel=tcg -cpu qemu64 -m 3072 -smp 2
        -display none -monitor none -serial "file:$log" -no-reboot
        -device virtio-rng-pci
        -drive "if=none,id=target,format=raw,file=$TARGET,cache=writeback"
        -device "virtio-blk-pci,drive=target,serial=DUCK_TARGET_${firmware^^}"
        -drive "if=none,id=backup,format=raw,file=$BACKUP,cache=writeback"
        -device "virtio-blk-pci,drive=backup,serial=DUCK_BACKUP_${firmware^^}"
    )
    if [[ "$firmware" == "uefi" ]]; then
        QEMU_ARGS+=(
            -drive "if=pflash,unit=0,format=raw,readonly=on,file=$OVMF_CODE"
            -drive "if=pflash,unit=1,format=raw,file=$vars"
        )
    fi
    if [[ "$with_live" == "yes" ]]; then
        QEMU_ARGS+=(
            -drive "if=none,id=livecd,media=cdrom,format=raw,file=$ISO,readonly=on"
            -device virtio-scsi-pci,id=scsi
            -device scsi-cd,drive=livecd
            -boot order=d
        )
    else
        QEMU_ARGS+=(-boot order=c)
    fi
}

run_live_case() {
    local firmware="$1" mode="$2"
    local log="$WORK_DIR/${firmware}-${mode}-live.serial.log"
    local vars="$WORK_DIR/${firmware}-${mode}-vars.fd"
    cp "$OVMF_VARS" "$vars"
    build_qemu_args "$firmware" "$log" "$vars" yes
    "$QEMU" "${QEMU_ARGS[@]}" &
    local pid=$!
    wait_for_marker "$log" "DUCK_QEMU_LIVE_GUI_SESSION_READY" "$pid" "$TIMEOUT"
    case "$mode" in
        rollback) wait_for_marker "$log" "DUCK_QEMU_ROLLBACK_OK firmware=$firmware" "$pid" "$TIMEOUT" ;;
        recover) wait_for_marker "$log" "DUCK_QEMU_MANUAL_RECOVERY_OK firmware=$firmware" "$pid" "$TIMEOUT" ;;
        install) wait_for_marker "$log" "DUCK_QEMU_INSTALL_STAGED firmware=$firmware" "$pid" "$TIMEOUT" ;;
    esac
    wait "$pid" || true
    printf '%s\n' "$vars"
}

run_first_boot() {
    local firmware="$1" vars="$2"
    local log="$WORK_DIR/${firmware}-firstboot.serial.log"
    QEMU_ARGS=(
        -machine q35,accel=tcg -cpu qemu64 -m 3072 -smp 2
        -display none -monitor none -serial "file:$log" -no-reboot
        -drive "if=none,id=target,format=raw,file=$TARGET,cache=writeback"
        -device "virtio-blk-pci,drive=target,serial=DUCK_TARGET_${firmware^^}"
        -boot order=c
    )
    if [[ "$firmware" == "uefi" ]]; then
        QEMU_ARGS+=(
            -drive "if=pflash,unit=0,format=raw,readonly=on,file=$OVMF_CODE"
            -drive "if=pflash,unit=1,format=raw,file=$vars"
        )
    fi
    "$QEMU" "${QEMU_ARGS[@]}" &
    local pid=$!
    wait_for_marker "$log" "DUCK_QEMU_FIRST_BOOT_OK" "$pid" "$TIMEOUT"
    wait "$pid" || true
}

verify_install() {
    local firmware="$1"
    local rows="$WORK_DIR/${firmware}-installed-partitions.txt"
    partition_rows "$TARGET" > "$rows"
    [[ "$(wc -l < "$rows")" -eq 3 ]] || {
        echo "$firmware install did not add exactly one partition" >&2
        cat "$rows" >&2
        return 1
    }
    local duck_number
    duck_number="$(awk 'END {print $1}' "$rows")"
    TARGET_LOOP="$(losetup --find --show --partscan "$TARGET")"
    udevadm settle
    ROOT_MOUNT="$WORK_DIR/installed-root"
    mkdir -p "$ROOT_MOUNT"
    mount "${TARGET_LOOP}p${duck_number}" "$ROOT_MOUNT"
    [[ -f "$ROOT_MOUNT/etc/duck-qemu-installed" ]] || {
        echo "Duck OS root payload missing" >&2
        return 1
    }
    grep -Fq "menuentry 'Duck OS'" "$ROOT_MOUNT/boot/grub/grub.cfg"
    if [[ "$firmware" == "uefi" ]]; then
        grep -Fq "menuentry 'Windows Boot Manager'" "$ROOT_MOUNT/boot/grub/grub.cfg"
        ESP_MOUNT="$WORK_DIR/esp-verify"
        mkdir -p "$ESP_MOUNT"
        mount "${TARGET_LOOP}p1" "$ESP_MOUNT"
        [[ -s "$ESP_MOUNT/EFI/DUCKOS/grubx64.efi" ]] || {
            echo "Duck UEFI loader missing" >&2
            return 1
        }
        [[ -s "$ESP_MOUNT/EFI/Microsoft/Boot/bootmgfw.efi" ]] || {
            echo "Microsoft loader disappeared" >&2
            return 1
        }
        local before after
        before="$(cat "$WORK_DIR/windows-loader.sha256")"
        after="$(sha256sum "$ESP_MOUNT/EFI/Microsoft/Boot/bootmgfw.efi" | awk '{print $1}')"
        [[ "$before" == "$after" ]] || {
            echo "Microsoft loader contents changed" >&2
            return 1
        }
        umount "$ESP_MOUNT"
        ESP_MOUNT=""
    else
        grep -Fq "menuentry 'Duck QEMU Existing Linux'" "$ROOT_MOUNT/boot/grub/grub.cfg"
    fi
    umount "$ROOT_MOUNT"
    ROOT_MOUNT=""
    losetup -d "$TARGET_LOOP"
    TARGET_LOOP=""
}

verify_rollback() {
    local firmware="$1" mode="$2"
    local current="$WORK_DIR/${firmware}-${mode}-after-partitions.txt"
    partition_rows "$TARGET" > "$current"
    if ! cmp -s "$WORK_DIR/${firmware}-${mode}-before-partitions.txt" "$current"; then
        echo "$firmware $mode recovery changed the partition table" >&2
        diff -u "$WORK_DIR/${firmware}-${mode}-before-partitions.txt" "$current" >&2 || true
        return 1
    fi
    local mbr_now="$WORK_DIR/${firmware}-${mode}-mbr-after.bin"
    dd if="$TARGET" of="$mbr_now" bs=446 count=1 status=none
    cmp "$WORK_DIR/${firmware}-${mode}-mbr-before.bin" "$mbr_now"
    if [[ "$firmware" == "bios" ]]; then
        local bios_part_start bios_part_end bios_part_sectors bios_now
        read -r bios_part_start bios_part_end < <(
            sgdisk --print "$TARGET" | awk '$1 == 1 {print $2, $3; exit}'
        )
        bios_part_sectors=$((bios_part_end - bios_part_start + 1))
        bios_now="$WORK_DIR/${firmware}-${mode}-bios-boot-after.bin"
        dd if="$TARGET" of="$bios_now" bs=512 skip="$bios_part_start" count="$bios_part_sectors" status=none
        cmp "$WORK_DIR/${firmware}-${mode}-bios-boot-before.bin" "$bios_now"
    fi
    if [[ "$firmware" == "uefi" ]]; then
        TARGET_LOOP="$(losetup --find --show --partscan "$TARGET")"
        ESP_MOUNT="$WORK_DIR/esp-rollback"
        mkdir -p "$ESP_MOUNT"
        mount "${TARGET_LOOP}p1" "$ESP_MOUNT"
        [[ ! -e "$ESP_MOUNT/EFI/DUCKOS" ]] || {
            echo "EFI/DUCKOS remained after rollback" >&2
            return 1
        }
        [[ -s "$ESP_MOUNT/EFI/Microsoft/Boot/bootmgfw.efi" ]] || {
            echo "Microsoft EFI loader was lost during rollback" >&2
            return 1
        }
        local before after
        before="$(cat "$WORK_DIR/windows-loader.sha256")"
        after="$(sha256sum "$ESP_MOUNT/EFI/Microsoft/Boot/bootmgfw.efi" | awk '{print $1}')"
        [[ "$before" == "$after" ]] || {
            echo "Microsoft EFI loader changed during rollback" >&2
            return 1
        }
        umount "$ESP_MOUNT"
        ESP_MOUNT=""
        losetup -d "$TARGET_LOOP"
        TARGET_LOOP=""
    fi
}

run_one() {
    local firmware="$1" mode="$2"
    echo "=== QEMU ${firmware^^} / $mode ==="
    make_target_disk "$firmware" "$mode"
    local before="$WORK_DIR/${firmware}-${mode}-before-partitions.txt"
    partition_rows "$TARGET" > "$before"
    dd if="$TARGET" of="$WORK_DIR/${firmware}-${mode}-mbr-before.bin" bs=446 count=1 status=none
    if [[ "$firmware" == "bios" ]]; then
        local bios_start bios_end bios_sectors
        read -r bios_start bios_end < <(
            sgdisk --print "$TARGET" | awk '$1 == 1 {print $2, $3; exit}'
        )
        bios_sectors=$((bios_end - bios_start + 1))
        dd if="$TARGET" of="$WORK_DIR/${firmware}-${mode}-bios-boot-before.bin" bs=512 skip="$bios_start" count="$bios_sectors" status=none
    fi
    make_backup_disk "$firmware" "$mode"
    local vars
    vars="$(run_live_case "$firmware" "$mode")"
    if [[ "$mode" == "install" ]]; then
        verify_install "$firmware"
        run_first_boot "$firmware" "$vars"
    else
        verify_rollback "$firmware" "$mode"
    fi
}

run_one uefi install
run_one uefi rollback
run_one uefi recover
run_one bios install
run_one bios rollback
run_one bios recover

echo "DUCK_DUALBOOT_QEMU_MATRIX_OK"

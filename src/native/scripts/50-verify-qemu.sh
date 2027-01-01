#!/usr/bin/env bash
set -Eeuo pipefail

ISO_PATH="${1:-}"
[[ -n "$ISO_PATH" ]] || {
    echo "usage: $0 path/to/DuckOS-x86_64.iso" >&2
    exit 2
}
[[ -s "$ISO_PATH" ]] || {
    echo "verify-qemu: ISO is missing or empty: $ISO_PATH" >&2
    exit 1
}
ISO_PATH="$(cd "$(dirname "$ISO_PATH")" && pwd)/$(basename "$ISO_PATH")"

QEMU="${QEMU:-qemu-system-x86_64}"
BOOT_TIMEOUT="${BOOT_TIMEOUT:-90}"
OVMF_CODE="${OVMF_CODE:-/usr/share/OVMF/OVMF_CODE_4M.fd}"
OVMF_VARS="${OVMF_VARS:-/usr/share/OVMF/OVMF_VARS_4M.fd}"
WORK_ROOT="$(mktemp -d "${TMPDIR:-/tmp}/duck-qemu-verify.XXXXXX")"
QEMU_PID=""

cleanup() {
    if [[ -n "$QEMU_PID" ]] && kill -0 "$QEMU_PID" 2>/dev/null; then
        kill -TERM "$QEMU_PID" 2>/dev/null || true
        wait "$QEMU_PID" 2>/dev/null || true
    fi
    rm -rf "$WORK_ROOT"
}
trap cleanup EXIT INT TERM

fail() {
    printf 'verify-qemu: %s\n' "$*" >&2
    exit 1
}

command -v "$QEMU" >/dev/null 2>&1 || fail "missing QEMU executable: $QEMU"
command -v xorriso >/dev/null 2>&1 || fail "missing xorriso"
command -v grep >/dev/null 2>&1 || fail "missing grep"

iso_size="$(stat -c '%s' "$ISO_PATH")"
(( iso_size >= 65536 )) || fail "ISO is unexpectedly small (${iso_size} bytes)"

inspect_iso() {
    local filename="$1"
    local listing="$WORK_ROOT/iso-${filename}.txt"

    if ! xorriso -indev "$ISO_PATH" -find / -name "$filename" -print >"$listing" 2>&1; then
        cat "$listing" >&2
        fail "xorriso could not inspect ISO for $filename"
    fi
    if ! grep -Fq "$filename" "$listing"; then
        cat "$listing" >&2
        fail "ISO is missing required file: $filename"
    fi
}

for required_file in kernel.elf initramfs.cpio limine.conf limine-bios.sys limine-bios-cd.bin limine-uefi-cd.bin BOOTX64.EFI; do
    inspect_iso "$required_file"
done

run_case() {
    local mode="$1"
    local log="$WORK_ROOT/${mode}.serial.log"
    local qemu_log="$WORK_ROOT/${mode}.qemu.log"
    local vars_copy="$WORK_ROOT/${mode}-OVMF_VARS.fd"
    local deadline
    local success=0
    local -a qemu_args

    : >"$log"
    : >"$qemu_log"

    qemu_args=(
        -machine q35,accel=tcg
        -cpu qemu64
        -m 512M
        -smp 2
        -cdrom "$ISO_PATH"
        -boot order=d
        -serial "file:$log"
        -monitor none
        -display none
        -no-reboot
        -no-shutdown
    )

    if [[ "$mode" == "uefi" ]]; then
        [[ -f "$OVMF_CODE" ]] || fail "OVMF_CODE does not exist: $OVMF_CODE"
        [[ -f "$OVMF_VARS" ]] || fail "OVMF_VARS does not exist: $OVMF_VARS"
        cp "$OVMF_VARS" "$vars_copy"
        qemu_args=(
            -machine q35,accel=tcg
            -cpu qemu64
            -m 512M
            -smp 2
            -drive "if=pflash,format=raw,readonly=on,file=$OVMF_CODE"
            -drive "if=pflash,format=raw,file=$vars_copy"
            -cdrom "$ISO_PATH"
            -boot order=d
            -serial "file:$log"
            -monitor none
            -display none
            -no-reboot
            -no-shutdown
        )
    fi

    printf 'verify-qemu: starting %s boot test\n' "$mode"
    "$QEMU" "${qemu_args[@]}" >"$qemu_log" 2>&1 &
    QEMU_PID=$!
    deadline=$((SECONDS + BOOT_TIMEOUT))

    while (( SECONDS < deadline )); do
        if grep -Fq "[reaper] freestanding stage-zero module executed; status=passed" "$log" &&
           grep -Fq "[mora] kernel framebuffer shell rendered; input=pending userspace=pending" "$log" &&
           grep -Fq "[boot] early kernel stage complete" "$log" &&
           grep -Fq "[initramfs] newc archive validated" "$log"; then
            success=1
            break
        fi

        if grep -Eiq 'kernel panic|unsupported Limine base revision|first module is not a valid newc archive|no boot modules supplied' "$log" ||
           grep -Fq "[reaper] freestanding stage-zero module failed" "$log"; then
            break
        fi

        if ! kill -0 "$QEMU_PID" 2>/dev/null; then
            wait "$QEMU_PID" 2>/dev/null || true
            QEMU_PID=""
            break
        fi

        sleep 1
    done

    if [[ -n "$QEMU_PID" ]]; then
        kill -TERM "$QEMU_PID" 2>/dev/null || true
        wait "$QEMU_PID" 2>/dev/null || true
        QEMU_PID=""
    fi

    if (( success != 1 )); then
        printf '\n--- %s serial log ---\n' "$mode" >&2
        cat "$log" >&2 || true
        printf '\n--- %s QEMU log ---\n' "$mode" >&2
        cat "$qemu_log" >&2 || true
        fail "$mode boot did not reach the expected kernel and initramfs validation markers within ${BOOT_TIMEOUT}s"
    fi

    printf 'verify-qemu: %s boot passed\n' "$mode"
    grep -E 'DAK kernel bring-up|\\[reaper\\]|\\[boot\\]|\\[initramfs\\]' "$log" || true
}

run_case bios
run_case uefi

printf 'verify-qemu: BIOS and UEFI smoke tests passed\n'

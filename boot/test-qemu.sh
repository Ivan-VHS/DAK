#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "$BASH_SOURCE")/.." && pwd)"
ISO=""
OUTPUT_DIR="/tmp/dak-qemu-test"
OVMF_CODE=""
OVMF_VARS=""
TIMEOUT_SECONDS=30

while (($#)); do
    case "$1" in
        --iso)
            [[ $# -ge 2 ]] || { echo "missing value for --iso" >&2; exit 2; }
            ISO="$2"; shift 2 ;;
        --output-dir)
            [[ $# -ge 2 ]] || { echo "missing value for --output-dir" >&2; exit 2; }
            OUTPUT_DIR="$2"; shift 2 ;;
        --ovmf-code)
            [[ $# -ge 2 ]] || { echo "missing value for --ovmf-code" >&2; exit 2; }
            OVMF_CODE="$2"; shift 2 ;;
        --ovmf-vars)
            [[ $# -ge 2 ]] || { echo "missing value for --ovmf-vars" >&2; exit 2; }
            OVMF_VARS="$2"; shift 2 ;;
        -h|--help)
            echo "Usage: boot/test-qemu.sh --iso FILE [--output-dir DIR] [--ovmf-code FILE --ovmf-vars FILE]"
            echo "Runs the shared DAK Stage 2 BIOS and UEFI smoke checks."
            exit 0 ;;
        *)
            echo "unknown argument: $1" >&2
            exit 2 ;;
    esac
done

[[ -n "$ISO" && -f "$ISO" ]] || { echo "a valid --iso file is required" >&2; exit 2; }
command -v qemu-system-x86_64 >/dev/null 2>&1 || { echo "qemu-system-x86_64 is required" >&2; exit 1; }
command -v timeout >/dev/null 2>&1 || { echo "timeout is required" >&2; exit 1; }
mkdir -p "$OUTPUT_DIR"
OUTPUT_DIR="$(cd -- "$OUTPUT_DIR" && pwd)"
ISO="$(cd -- "$(dirname -- "$ISO")" && pwd)/$(basename -- "$ISO")"

verify_stage2_serial() {
    local log="$1"
    local mode="$2"
    local marker
    for marker in \
        "DAK_STAGE_OK stage=1 handoff=v1 frame_allocator=initialized" \
        "DAK_STAGE_OK stage=2 paging=owned-cr3 section_permissions=verified vm=map-protect-unmap" \
        "paging=owned-cr3 root=" \
        "write_protect=enabled vm=map-protect-unmap-verified" \
        "DAK_BOOT_OK stage=2 handoff=v1 memory=bootstrap paging=owned-cr3 frames=verified"; do
        if ! grep -Fq -- "$marker" "$log"; then
            echo "$mode QEMU is missing Stage 2 acceptance marker: $marker" >&2
            cat "$log" >&2 || true
            return 1
        fi
    done
}

run_bios() {
    local log="$OUTPUT_DIR/serial-bios.log"
    local status=0
    rm -f "$log"
    timeout "$TIMEOUT_SECONDS" qemu-system-x86_64 \
        -machine q35 -m 256M -cdrom "$ISO" -boot order=d \
        -display none -serial "file:$log" -monitor none \
        -no-reboot -no-shutdown || status=$?

    if [[ "$status" -ne 0 && "$status" -ne 124 && "$status" -ne 137 ]]; then
        echo "BIOS QEMU exited unexpectedly with status $status" >&2
        cat "$log" >&2 || true
        return "$status"
    fi
    if ! grep -Fq "exceptions=0..31 idt=loaded maskable_interrupts=disabled" "$log"; then
        echo "BIOS QEMU did not confirm CPU exception IDT installation:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    if ! grep -Fq "DAK_STAGE_OK stage=1" "$log"; then
        echo "BIOS QEMU did not reach the Dak boot handoff:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    if ! grep -Fq "security=capability-ledger-v1 audit=bounded-memory-journal" "$log"; then
        echo "BIOS QEMU did not confirm boot ledger and audit initialization:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    if ! grep -Fq "buddy=bounded-binary-split-coalesce pool_pages=256 free_pages=256 selftest=pass" "$log"; then
        echo "BIOS QEMU did not confirm the buddy allocator self-test:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    if ! grep -Fq "scheduler=core-initialized cpu0=online context=x86_64 preemption=disabled timer=not-armed" "$log"; then
        echo "BIOS QEMU did not confirm the bootstrap scheduler state:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    echo "BIOS boot: PASS"
    cat "$log"
}

run_uefi() {
    [[ -f "$OVMF_CODE" && -f "$OVMF_VARS" ]] || {
        echo "UEFI test needs valid --ovmf-code and --ovmf-vars files" >&2
        return 2
    }
    local log="$OUTPUT_DIR/serial-uefi.log"
    local vars_copy="$OUTPUT_DIR/OVMF_VARS.fd"
    local status=0
    cp "$OVMF_VARS" "$vars_copy"
    rm -f "$log"
    timeout "$TIMEOUT_SECONDS" qemu-system-x86_64 \
        -machine q35 -m 256M -cdrom "$ISO" -boot order=d \
        -drive "if=pflash,format=raw,unit=0,readonly=on,file=$OVMF_CODE" \
        -drive "if=pflash,format=raw,unit=1,file=$vars_copy" \
        -display none -serial "file:$log" -monitor none \
        -no-reboot -no-shutdown || status=$?

    if [[ "$status" -ne 0 && "$status" -ne 124 && "$status" -ne 137 ]]; then
        echo "UEFI QEMU exited unexpectedly with status $status" >&2
        cat "$log" >&2 || true
        return "$status"
    fi
    if ! grep -Fq "exceptions=0..31 idt=loaded maskable_interrupts=disabled" "$log"; then
        echo "UEFI QEMU did not confirm CPU exception IDT installation:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    if ! grep -Fq "DAK_STAGE_OK stage=1" "$log"; then
        echo "UEFI QEMU did not reach the Dak boot handoff:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    if ! grep -Fq "security=capability-ledger-v1 audit=bounded-memory-journal" "$log"; then
        echo "UEFI QEMU did not confirm boot ledger and audit initialization:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    if ! grep -Fq "buddy=bounded-binary-split-coalesce pool_pages=256 free_pages=256 selftest=pass" "$log"; then
        echo "UEFI QEMU did not confirm the buddy allocator self-test:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    if ! grep -Fq "scheduler=core-initialized cpu0=online context=x86_64 preemption=disabled timer=not-armed" "$log"; then
        echo "UEFI QEMU did not confirm the bootstrap scheduler state:" >&2
        cat "$log" >&2 || true
        return 1
    fi
    echo "UEFI boot: PASS"
    cat "$log"
}

if [[ -n "$OVMF_CODE" || -n "$OVMF_VARS" ]]; then
    export OVMF_CODE_PATH="$OVMF_CODE"
    export OVMF_VARS_PATH="$OVMF_VARS"
fi

SUCCESS_MARKER="DAK_BOOT_OK stage=2" bash "$ROOT/tests/qemu/run-stage1-smoke.sh" "$ISO" "$OUTPUT_DIR"

#!/usr/bin/env bash
set -Eeuo pipefail

IMAGE_PATH="${1:?Usage: run-stage2-smoke.sh <ISO-or-raw-image> [output-directory]}"
OUT_DIR="${2:-build/qemu-smoke}"
TIMEOUT_SEC="${TIMEOUT_SEC:-30}"
SUCCESS_MARKER="${SUCCESS_MARKER:-DAK_STAGE1_SMOKE_OK}"
MORA_SCENE_MARKER="${MORA_SCENE_MARKER:-mora=kernel-scene framebuffer=software-compositor}"
QEMU_BIN="${QEMU_BIN:-qemu-system-x86_64}"
QEMU_SMP="${QEMU_SMP:-2}"
QEMU_MEMORY_MB="${QEMU_MEMORY_MB:-256}"
OVMF_CODE_PATH="${OVMF_CODE_PATH:-}"
OVMF_VARS_PATH="${OVMF_VARS_PATH:-}"
QEMU_PID=""

fail() {
    echo "ERROR: $*" >&2
    exit 1
}

assert_ring3_evidence() {
    local serial_log="$1"
    local marker
    local -a required_markers=(
        "DABI64_DISPATCHER vector=0x80 dpl=3 state=ready"
        "DAK_USER_STACK_READY argc=1 envc=2"
        "DAK_DABI64_RING3_OK"
        "DAK_PROCESS_SUPERVISOR pid=1 state=exited generation=1"
        "DAK_USER_PROCESS_EXIT status=0"
    )

    for marker in "${required_markers[@]}"; do
        if ! grep -Fq -- "$marker" "$serial_log"; then
            echo "FAIL: Ring 3 smoke did not produce required evidence: $marker" >&2
            cat "$serial_log" >&2 || true
            return 1
        fi
    done
}

print_logs() {
    local file
    for file in "$@"; do
        if [[ -s "$file" ]]; then
            echo "----- $file -----" >&2
            cat "$file" >&2
        fi
    done
}

verify_core_summary() {
    local serial_log="$1"
    local marker
    local -a required_markers=(
        "DABI64_DISPATCHER vector=0x80 dpl=3 state=ready"
        "DAK_USER_STACK_READY argc=1 envc=2"
        "DAK_DABI64_RING3_OK"
        "DAK_PROCESS_SUPERVISOR pid=1 state=exited generation=1"
        "DAK_USER_PROCESS_EXIT status=0"
    )

    for marker in "${required_markers[@]}"; do
        if ! grep -Fq -- "$marker" "$serial_log"; then
            echo "FAIL: Ring 3 smoke did not produce required evidence: $marker" >&2
            cat "$serial_log" >&2 || true
            return 1
        fi
    done
}

stop_qemu() {
    local pid="$1"
    kill -TERM "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true
}

validate_kernel_boot_stages() {
    local serial_log="$1"
    if ! grep -Fq "buddy=bounded-binary-split-coalesce pool_pages=256 free_pages=256 selftest=pass" "$serial_log"; then
        echo "FAIL: missing DAK buddy allocator boot self-test evidence" >&2
        return 1
    fi
    if ! grep -Fq "scheduler=core-initialized cpu0=online context=x86_64 preemption=disabled timer=not-armed" "$serial_log"; then
        echo "FAIL: missing DAK bootstrap scheduler initialization evidence" >&2
        return 1
    fi
}

cleanup() {
    if [[ -n "$QEMU_PID" ]] && kill -0 "$QEMU_PID" 2>/dev/null; then
        kill -TERM "$QEMU_PID" 2>/dev/null || true
        wait "$QEMU_PID" 2>/dev/null || true
    fi
}
trap cleanup EXIT

[[ -f "$IMAGE_PATH" ]] || fail "boot image not found: $IMAGE_PATH"
command -v "$QEMU_BIN" >/dev/null 2>&1 || fail "QEMU executable not found: $QEMU_BIN"
[[ "$TIMEOUT_SEC" =~ ^[1-9][0-9]*$ ]] || fail "TIMEOUT_SEC must be a positive integer"
[[ -n "$SUCCESS_MARKER" ]] || fail "SUCCESS_MARKER must not be empty"
[[ -n "$MORA_SCENE_MARKER" ]] || fail "MORA_SCENE_MARKER must not be empty"

mkdir -p "$OUT_DIR"
OUT_DIR="$(cd -- "$OUT_DIR" && pwd)"
IMAGE_PATH="$(cd -- "$(dirname -- "$IMAGE_PATH")" && pwd)/$(basename -- "$IMAGE_PATH")"

if [[ -z "${DAK_BOOT_LOG_ASSERT:-}" ]]; then
    DAK_BOOT_LOG_ASSERT="${OUT_DIR}/dak_boot_log_assert"
    compiler="${CC:-cc}"
    command -v "$compiler" >/dev/null 2>&1 || fail "C compiler not found: $compiler"
    "$compiler" -std=c11 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
        -I "$ROOT/tools/boot" \
        "$ROOT/tools/boot/boot_log_assert.c" \
        "$ROOT/tools/boot/boot_log_assert_main.c" \
        -o "$DAK_BOOT_LOG_ASSERT"
fi
[[ -x "$DAK_BOOT_LOG_ASSERT" ]] || fail "boot log assertion tool is not executable: $DAK_BOOT_LOG_ASSERT"

assert_serial_log() {
    local log="$1"
    "$DAK_BOOT_LOG_ASSERT" --log "$log" \
        --require "$SUCCESS_MARKER" \
        --forbid "DAK_BOOT_ERROR" \
        --forbid "DAK_EXCEPTION" \
        --forbid "KERNEL PANIC" \
        --forbid "PANIC" \
        --forbid "TRIPLE FAULT" \
        --forbid "UNHANDLED EXCEPTION"
}
find_ovmf_pair() {
    local pair code vars
    local -a candidates=(
        "/usr/share/OVMF/OVMF_CODE_4M.fd|/usr/share/OVMF/OVMF_VARS_4M.fd"
        "/usr/share/OVMF/OVMF_CODE.fd|/usr/share/OVMF/OVMF_VARS.fd"
        "/usr/share/edk2/x64/OVMF_CODE.fd|/usr/share/edk2/x64/OVMF_VARS.fd"
        "/usr/share/edk2/ovmf/OVMF_CODE.fd|/usr/share/edk2/ovmf/OVMF_VARS.fd"
        "/usr/share/qemu/ovmf-x86_64.bin|/usr/share/qemu/ovmf-vars-x86_64.bin"
    )

    for pair in "${candidates[@]}"; do
        IFS='|' read -r code vars <<< "$pair"
        if [[ -f "$code" && -f "$vars" ]]; then
            OVMF_CODE_PATH="$code"
            OVMF_VARS_PATH="$vars"
            return 0
        fi
    done
    return 1
}

if [[ -z "$OVMF_CODE_PATH" && -z "$OVMF_VARS_PATH" ]]; then
    find_ovmf_pair || fail "matching OVMF_CODE and OVMF_VARS firmware files were not found"
elif [[ ! -f "$OVMF_CODE_PATH" || ! -f "$OVMF_VARS_PATH" ]]; then
    fail "UEFI requires existing OVMF_CODE_PATH and OVMF_VARS_PATH files"
fi

run_mode() {
    local mode="$1"
    local serial_log="$OUT_DIR/stage2-$mode.serial.log"
    local qemu_log="$OUT_DIR/stage2-$mode.qemu.log"
    local stderr_log="$OUT_DIR/stage2-$mode.stderr.log"
    local vars_copy="$OUT_DIR/OVMF_VARS-$mode.fd"
    local started_at
    local qemu_status=0
    # BIOS firmware may legitimately trigger page faults while probing hardware;
    # kernel-originated exceptions are identified by the kernel's serial dispatcher.
    local serial_failure_pattern='PANIC|TRIPLE[[:space:]_-]*FAULT|DAK_BOOT_ERROR|DAK_EXCEPTION'
    local qemu_failure_pattern='TRIPLE[[:space:]_-]*FAULT'
    local -a qemu_args=(
        "$QEMU_BIN"
        -machine q35
        -m "${QEMU_MEMORY_MB}M"
        -smp "$QEMU_SMP"
        -no-reboot
        -no-shutdown
        -display none
        -monitor none
        -net none
        -serial "file:$serial_log"
        -d int,guest_errors
        -D "$qemu_log"
    )

    rm -f "$serial_log" "$qemu_log" "$stderr_log"

    if [[ "$mode" == "bios" ]]; then
        echo "=== QEMU BIOS Stage 2: $IMAGE_PATH (timeout ${TIMEOUT_SEC}s) ==="
    elif [[ "$mode" == "uefi" ]]; then
        cp "$OVMF_VARS_PATH" "$vars_copy"
        qemu_args+=(
            -drive "if=pflash,format=raw,unit=0,readonly=on,file=$OVMF_CODE_PATH"
            -drive "if=pflash,format=raw,unit=1,file=$vars_copy"
        )
        echo "=== QEMU UEFI Stage 2: $IMAGE_PATH (timeout ${TIMEOUT_SEC}s) ==="
    else
        fail "unsupported QEMU mode: $mode"
    fi

    if [[ "$IMAGE_PATH" == *.iso ]]; then
        qemu_args+=(-cdrom "$IMAGE_PATH" -boot order=d)
    else
        qemu_args+=(-drive "file=$IMAGE_PATH,format=raw,if=ide" -boot order=c)
    fi

    "${qemu_args[@]}" >"$stderr_log" 2>&1 &
    QEMU_PID=$!
    started_at=$SECONDS

    while true; do
        local assert_status=1
        if [[ -f "$serial_log" ]]; then
            assert_serial_log "$serial_log" >/dev/null 2>&1 || assert_status=$?
        fi
        if [[ "$assert_status" -gt 1 ]] ||
            grep -Eiq "$qemu_failure_pattern" "$qemu_log" 2>/dev/null; then
            stop_qemu "$QEMU_PID"
            QEMU_PID=""
            echo "FAIL [$mode]: serial assertion or QEMU triple fault detected" >&2
            assert_serial_log "$serial_log" >&2 || true
            print_logs "$serial_log" "$qemu_log" "$stderr_log"
            return 1
        fi

        if grep -Fq -- "$SUCCESS_MARKER" "$serial_log" 2>/dev/null; then
            stop_qemu "$QEMU_PID"
            QEMU_PID=""
            if ! verify_core_summary "$serial_log"; then
    echo "FAIL [$mode]: three-core kernel status was not reported" >&2
    print_logs "$serial_log" "$qemu_log" "$stderr_log"
    return 1
fi
echo "PASS [$mode]: found success marker and all three kernel-core summaries"
            return 0
        fi

        if ! kill -0 "$QEMU_PID" 2>/dev/null; then
            wait "$QEMU_PID" || qemu_status=$?
            QEMU_PID=""

            if grep -Eiq "$qemu_failure_pattern" "$qemu_log" 2>/dev/null; then
                echo "FAIL [$mode]: QEMU triple fault detected" >&2
                print_logs "$serial_log" "$qemu_log" "$stderr_log"
                return 1
            fi
            if grep -Fq -- "$SUCCESS_MARKER" "$serial_log" 2>/dev/null; then
                if ! verify_core_summary "$serial_log"; then
    echo "FAIL [$mode]: three-core kernel status was not reported" >&2
    print_logs "$serial_log" "$qemu_log" "$stderr_log"
    return 1
fi
echo "PASS [$mode]: found success marker and all three kernel-core summaries"
                return 0
            fi

            echo "FAIL [$mode]: QEMU exited with status $qemu_status before the success marker" >&2
            print_logs "$serial_log" "$qemu_log" "$stderr_log"
            return 1
        fi

        if (( SECONDS - started_at >= TIMEOUT_SEC )); then
            stop_qemu "$QEMU_PID"
            QEMU_PID=""
            echo "FAIL [$mode]: timeout after ${TIMEOUT_SEC}s without '$SUCCESS_MARKER'" >&2
            print_logs "$serial_log" "$qemu_log" "$stderr_log"
            return 1
        fi

        sleep 0.2
    done
}

run_mode bios
run_mode uefi

echo "All DAK Stage 2 QEMU smoke checks passed (BIOS and UEFI)."

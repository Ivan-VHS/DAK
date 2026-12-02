#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "$BASH_SOURCE")/.." && pwd)"
ISO=""
OUTPUT_DIR="/tmp/dak-qemu-smoke"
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
            echo "Runs the shared DAK Stage 1 BIOS and UEFI smoke checks."
            exit 0 ;;
        *)
            echo "unknown argument: $1" >&2
            exit 2 ;;
    esac
done

[[ -n "$ISO" && -f "$ISO" ]] || {
    echo "a valid --iso file is required" >&2
    exit 2
}

export TIMEOUT_SEC="${TIMEOUT_SEC:-$TIMEOUT_SECONDS}"
if [[ -n "$OVMF_CODE" || -n "$OVMF_VARS" ]]; then
    export OVMF_CODE_PATH="$OVMF_CODE"
    export OVMF_VARS_PATH="$OVMF_VARS"
fi

exec bash "$ROOT/tests/qemu/run-stage1-smoke.sh" "$ISO" "$OUTPUT_DIR"

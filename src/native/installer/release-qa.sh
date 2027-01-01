#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "$0")/../.." && pwd)"
ISO=""
OUT_DIR="$ROOT/build/duck-release-qa"
EXPECTED_MARKER="DAK_STAGE1_SMOKE_OK"
VERIFY_SIDECAR=1
COMPARE_A=""
COMPARE_B=""

while (($#)); do
    case "$1" in
        --iso)
            [[ $# -ge 2 ]] || { echo "missing --iso value" >&2; exit 2; }
            ISO="$2"; shift 2 ;;
        --output-dir)
            [[ $# -ge 2 ]] || { echo "missing --output-dir value" >&2; exit 2; }
            OUT_DIR="$2"; shift 2 ;;
        --expected-marker)
            [[ $# -ge 2 ]] || { echo "missing --expected-marker value" >&2; exit 2; }
            EXPECTED_MARKER="$2"; shift 2 ;;
        --no-sidecar)
            VERIFY_SIDECAR=0; shift ;;
        --compare-builds)
            [[ $# -ge 3 ]] || { echo "usage: --compare-builds FIRST.iso SECOND.iso" >&2; exit 2; }
            COMPARE_A="$2"; COMPARE_B="$3"; shift 3 ;;
        -h|--help)
            cat <<'EOF'
Usage:
  native/installer/release-qa.sh --iso IMAGE.iso [--output-dir DIR]
  native/installer/release-qa.sh --compare-builds FIRST.iso SECOND.iso

The ISO smoke path boots the supplied Stage 1 image under QEMU BIOS and UEFI.
It does not claim that a disk installation or Duck userspace has been tested.
EOF
            exit 0 ;;
        *) echo "unknown argument: $1" >&2; exit 2 ;;
    esac
done

if [[ -n "$COMPARE_A" ]]; then
    [[ -f "$COMPARE_A" && -f "$COMPARE_B" ]] || {
        echo "both comparison images must exist" >&2
        exit 2
    }
    cmp --silent "$COMPARE_A" "$COMPARE_B" || {
        echo "reproducibility check failed: outputs differ" >&2
        exit 1
    }
    sha256sum "$COMPARE_A" "$COMPARE_B"
    echo "reproducibility: PASS (byte-identical inputs)"
    exit 0
fi

[[ -n "$ISO" && -f "$ISO" ]] || {
    echo "a valid --iso file is required" >&2
    exit 2
}
if [[ "$VERIFY_SIDECAR" -eq 1 ]]; then
    [[ -f "$ISO.sha256" ]] || {
        echo "missing SHA-256 sidecar: $ISO.sha256" >&2
        exit 1
    }
    (cd -- "$(dirname -- "$ISO")" && sha256sum --check "$(basename -- "$ISO").sha256")
fi

mkdir -p "$OUT_DIR"
SUCCESS_MARKER="$EXPECTED_MARKER" \
    bash "$ROOT/tests/qemu/run-stage1-smoke.sh" "$ISO" "$OUT_DIR"

echo "release QA: Stage 1 BIOS/UEFI smoke PASS"
echo "scope: no installed-disk reboot, VFS mount or PID 1 claim"

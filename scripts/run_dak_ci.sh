#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT/build/dak-ci"
JOBS="${DAK_BUILD_JOBS:-2}"

require_tool() {
    command -v "$1" >/dev/null 2>&1 || {
        echo "required DAK verification tool is missing: $1" >&2
        exit 1
    }
}

for tool in cmake ninja qemu-system-x86_64 timeout readelf sha256sum; do
    require_tool "$tool"
done

echo "[1/5] Configure the canonical Ninja build"
cmake --preset dak-ci

echo "[2/5] Build host contracts and the freestanding x86-64 kernel"
cmake --build --preset dak-ci --parallel "$JOBS"

echo "[3/5] Run native contract tests"
ctest --preset dak-ci

echo "[4/5] Assemble the pinned BIOS/UEFI ISO through CMake"
cmake --build --preset dak-ci --target dak-boot-iso --parallel "$JOBS"
ISO="$BUILD_DIR/DuckOS-Stage1-x86_64.iso"
[[ -s "$ISO" ]] || { echo "expected boot image is missing: $ISO" >&2; exit 1; }
(cd "$BUILD_DIR" && sha256sum --check "$(basename -- "$ISO").sha256")

echo "[5/5] Verify the DAK kernel-ready boundary in QEMU"
QEMU_ARGS=(--iso "$ISO" --output-dir "$BUILD_DIR/qemu")
if [[ -n "${OVMF_CODE_PATH:-}" || -n "${OVMF_VARS_PATH:-}" ]]; then
    [[ -n "${OVMF_CODE_PATH:-}" && -n "${OVMF_VARS_PATH:-}" ]] || {
        echo "set both OVMF_CODE_PATH and OVMF_VARS_PATH to run the UEFI check" >&2
        exit 2
    }
    QEMU_ARGS+=(--ovmf-code "$OVMF_CODE_PATH" --ovmf-vars "$OVMF_VARS_PATH")
fi
bash "$ROOT/boot/test-qemu.sh" "${QEMU_ARGS[@]}"

echo "DAK CI verification: PASS"

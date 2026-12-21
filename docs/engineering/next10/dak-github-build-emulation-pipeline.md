# DAK GitHub build and QEMU emulation pipeline — NEXT-10

## Outcome

Turn DAK's existing pinned Stage 1 image build and BIOS/UEFI QEMU checks into one reproducible build → emulate → assert → evidence → package path. Preserve the existing Limine boot image and use the same scripts locally and in GitHub Actions. A passing check must require the real kernel marker \`DAK_BOOT_OK stage=1\` and reject boot errors, exceptions, panics and triple faults.

## Evidence-backed horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / confidence | Status |
|---|---|---|---|---|
| 1 | Inspect current image builder, QEMU scripts, workflows and release paths | Confirm pinned Limine build, real Stage 1 marker, BIOS/UEFI call sites and existing artifact workflows | Existing pipeline already present; mismatched success marker / High | Verified |
| 2 | Add bounded C11 serial-log assertion tool | Strict C11 compile; required marker, missing marker, forbidden pattern, malformed policy and long-line tests | Hosted log parser does not prove guest hardware / High | Implemented; local tests passed |
| 3 | Unify the QEMU entry point | \`boot/test-qemu.sh\` delegates once to the shared BIOS/UEFI runner; configurable timeout, memory and vCPU count | OVMF package paths vary / High | Implemented; syntax checked |
| 4 | Correct boot success and panic contracts | QEMU runner and workflows require \`DAK_BOOT_OK stage=1\`; reject \`DAK_BOOT_ERROR\`, \`DAK_EXCEPTION\`, panic and triple fault | Other boot paths may add markers later / High | Implemented; source assertions pending CI |
| 5 | Add deterministic build manifest and checksums | Artifact SHA-256, commit/ref, architecture, QEMU version, OVMF hashes and both serial-log hashes | Manifest is only as truthful as preceding gate / High | Implemented; Python tests passed |
| 6 | Integrate CTest and host manifest tests into Stage 1 CI | C11 assertion tests and Python manifest tests run before image emulation | Full repository CMake dependencies / Medium | Implemented; GitHub CI pending |
| 7 | Preserve diagnostics for failed and successful boot attempts | Artifact upload uses \`always()\` and retains serial, QEMU, CTest and manifest evidence | Artifact upload limits / High | Implemented; GitHub CI pending |
| 8 | Extend release image workflow | Same BIOS/UEFI runner, build manifest, checksums and tag-only GitHub Release publishing | Release permissions and large artifact sizes / Medium | Implemented; tag path not exercised |
| 9 | Add scheduled QEMU qualification matrix | Nightly x86_64 BIOS/UEFI runs with 1 and 2 virtual CPUs; no unsupported architecture claims | QEMU/OVMF runner variability / Medium | Implemented; schedule pending |
| 10 | Qualify and operationalize pipeline | Run workflow on GitHub, inspect artifacts, validate tag release path, document measured limits and fix failures | External GitHub Actions execution / Medium | Predicted |

## Known / Inferred / Unknown

**Known:** DAK already owns \`boot/build-iso.sh\`, a pinned Limine binary checksum, \`boot/test-qemu.sh\`, \`tests/qemu/run-stage1-smoke.sh\`, \`boot-image.yml\`, \`dak-verify.yml\` and \`release-iso.yml\`. The boot entry prints \`DAK_BOOT_OK stage=1\`; it does not print \`DAK_STAGE1_SMOKE_OK\`. The CMake ISO target emits \`Dak-Stage1-x86_64.iso\`, not \`DuckOS-Stage1-x86_64.iso\`.

**Inferred:** A single delegated QEMU runner and a strict serial-log assertion can make the existing BIOS/UEFI path reproducible without adding a second image format or changing the Limine boot ABI. Nightly vCPU profiles exercise boot compatibility only; they do not prove an SMP scheduler or AP startup.

**Unknown:** Whether GitHub Actions will complete all workflows under the repository's current runner/concurrency load; the exact OVMF package layout on future hosted-image versions; and whether future kernel builds will keep the same Stage 1 marker.

## Execution record

- Repository: \`Ivan-VHS/DAK\`
- Branch: \`feature/aether-2x-kernel-power\`
- Pull request: [#477](https://github.com/Ivan-VHS/DAK/pull/477)
- Added C11 serial assertion: \`tools/boot/boot_log_assert.c\`, \`tools/boot/boot_log_assert_main.c\`, \`tools/boot/boot_log_assert.h\`.
- Added focused tests: \`tests/test_boot_log_assert.c\`, \`tests/test_boot_manifest.py\`.
- Added manifest generator: \`scripts/write_boot_manifest.py\`.
- Added scheduled matrix: \`.github/workflows/nightly-matrix.yml\`.
- Local strict C11 assertion tests and Python manifest unit tests (6 cases, including missing success marker and kernel exception rejection) passed during implementation. Fake-QEMU orchestration also passed both BIOS/UEFI success paths and rejected a simulated `DAK_EXCEPTION`; this is a runner test only, not a real guest boot.
- The manifest accepts the exact runner log names `stage1-bios.serial.log` and `stage1-uefi.serial.log`. A discovered naming mismatch between those logs and the manifest check was corrected.
- GitHub CMake, real BIOS/UEFI QEMU and tag-release jobs remain pending until Actions completes.
- No aarch64/riscv64 boot profile, SMP scheduler validation, hardware release or device qualification is claimed.

## Next execution sequence

1. Run the CMake/CTest and Python test jobs from the updated branch.
2. Run the shared Stage 1 QEMU script for BIOS and UEFI and inspect both serial logs.
3. Verify generated manifest and SHA256SUMS against downloaded artifacts.
4. Exercise nightly \`-smp 1\` and \`-smp 2\` profiles; describe them only as boot checks.
5. Validate tag-triggered Release asset publication on a release tag, not on pull requests.
6. Recheck Actions cancellation and queue behavior after the first complete run.
7. Add a separate raw-disk/initramfs artifact only after DAK has an actual supported disk-image builder.
8. Add guest debug-exit/QMP only when the kernel has a defined test-completion ABI.
9. Extend to other architectures only with a bootloader, toolchain, image and emulator path in the repository.
10. Refresh this evidence record after the first complete GitHub run and retain the resulting artifacts.

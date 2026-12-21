# NEXT-10 — DAK processor power runtime and boot integration

**Task:** Connect the existing processor-control backend to the Limine Stage 1 boot path, register x86_64 frequency and thermal discovery slots, and enable automatic policy application without authorizing unqualified hardware writes.  
**Repository:** `Ivan-VHS/DAK`  
**Branch:** `feature/dak-power-runtime-boot-integration-20261209`

## Known / Inferred / Unknown

- **Known:** `DakProcessorPlatformOps` and its frequency/power-profile wrappers already exist in `native/processor_control`; both wrappers require `DAK_PROCESSOR_CAP_POWER_CONTROL` and non-null callbacks.
- **Known:** Stage 1 is built by an explicit freestanding object list in `boot/build-iso.sh`; `kernel/boot/entry.c::_start` is the Limine boot entry.
- **Known:** The processor-control documentation records no qualified vendor-specific MSR/P-state or thermal actuator.
- **Inferred:** Boot-time policy can safely initialize and discover capabilities on the BSP, but should not infer write permission from CPUID feature bits.
- **Unknown:** The supported real hardware matrix, vendor/model-specific HWP/P-state programming sequence, thermal limit interface, and physical machine test availability.
- **Unknown:** Whether the updated Stage 1 image passes a fresh QEMU BIOS/UEFI run; this execution session cannot clone the repository because `github.com` name resolution is unavailable.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect control plane, boot target, build graph and tests | Identify existing callback ABI, boot entry and freestanding source list | Search index was empty; direct tree/file inspection used | High | Verified |
| 2 | Define boot/runtime invariants | Automatic policy may be enabled, but writes require a qualified callback and power capability | No qualified vendor actuator exists; separate discovery from qualification | High | Verified |
| 3 | Implement runtime and adapter registry | Bounded records, stable IDs, topology generation, balanced default and automatic policy flag | Fixed registry may need resizing in a future topology expansion | High | Implemented |
| 4 | Implement x86_64 discovery | Vendor-specific CPUID discovery (Intel leaf 06H / AMD extended leaf 80000007H) populates frequency and thermal discovered records; no MSR writes | CPUID feature flags are not proof of usable control; remain read-only | High | Implemented |
| 5 | Connect runtime to `_start` | Boot initializes runtime, runs discovery and records apply status without failing on no qualified writer | Incorrect ordering could affect boot; place after base kernel integrity setup | High | Implemented |
| 6 | Add runtime to Stage 1 and CMake graphs | Freestanding compile/link objects and host test target are included; no hosted runtime dependency | Boot object list is manually maintained; keep both graphs aligned | High | Implemented |
| 7 | Add regression coverage | Discovery-only state cannot write; qualified fake writers auto-apply; disabling policy blocks requests; invalid capability/range rejected | Fake adapter validates contract only, not hardware behavior | High | Implemented |
| 8 | Compile, run CTest and boot QEMU BIOS/UEFI | Warnings-as-errors compile, processor tests, Stage 1 image build and both QEMU firmware paths pass | Local checkout unavailable; rely on branch CI when it starts; do not claim physical qualification | Medium | Blocked |
| 9 | Qualify vendor-specific frequency and thermal drivers | Per-vendor/model evidence, safe MSR access, bounds, thermal failsafe, rollback and physical test matrix | Hardware programming is risky; remain blocked until target and driver evidence exist | Low | Blocked |
| 10 | Review diff, CI, boot logs and publish maturity | Branch review/PR records code status and test evidence without overstating actuator support | CI may be delayed or unavailable; report exact run status | High | In progress |

## Implementation boundary

The runtime is integrated and automatic policy defaults to enabled with the balanced profile. CPUID discovery registers two x86_64 adapter slots in `DISCOVERED` state. Those records do not contain write callbacks and do not receive hardware writes. A platform driver must separately register a `QUALIFIED` adapter with a frequency or profile callback and `DAK_PROCESSOR_CAP_POWER_CONTROL` before automatic application can change hardware.

This task does **not** implement a vendor-specific P-state/HWP writer or thermal-limit actuator. Therefore it fixes the missing boot connection, registration and automatic-policy default, but does not claim actual physical frequency/thermal control is complete.

## Verification record

- GitHub branch source changes were written successfully.
- Repository-wide CMake build, CTest, Stage 1 ISO build, QEMU BIOS/UEFI boot and physical hardware tests have not yet been run in this execution session because no local checkout could be created (the container could not resolve `github.com`).
- The new host tests use fake callbacks to exercise qualification and automatic application. They do not validate a real device.

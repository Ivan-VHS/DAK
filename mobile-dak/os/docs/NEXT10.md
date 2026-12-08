# DAK ANTHEM Linux OS — NEXT-10 development forecast

**Task:** Linux OS foundation from the supplied DAK ANTHEM architecture specification  
**Branch:** `feat/dak-anthem-linux-os-foundation-20261208`  
**Baseline:** `main` at `341fce330b8a74b48ddf6d2276dff9ac2c2d733e`  
**Forecast status:** rolling; slots 1–4 verified, later stages remain forecast or blocked

## Known / Inferred / Unknown

### Known
- The repository already contains a DAK ANTHEM PWA and Android companion. Existing documentation explicitly says these are not a Linux mobile ROM, kernel or privileged OS session.
- The DAK bare-metal kernel path currently described by the root README is x86_64 Stage 1, not an arm64 Linux mobile kernel.
- The current mobile native C11 GlobalState store is process-local; it is not kernel-backed cross-process IPC.
- The existing mobile CI workflow can host a focused Linux CMake/CTest job.
- The five build/install helper scripts named in the supplied architecture guide are absent from the current repository tree.
- This task adds a host-testable C11 AnthemBus protocol/transport primitive with Linux peer-credential and sequenced-packet helpers.
- GCC 14.2 C11 Debug build and CTest pass; GCC AddressSanitizer + UndefinedBehaviorSanitizer build and CTest pass.

### Inferred
- A separate `mobile-dak/os/` Linux bring-up track is the lowest-risk way to evolve the supplied architecture without misrepresenting or breaking the existing Android companion.
- A daemon, service manifest and policy boundary must precede claims of production service IPC or early-user-space readiness.

### Unknown
- Exact phone model/codename, SoC, board revision, boot ROM/bootloader chain and unlock/recovery state.
- Availability, licence and reproducibility of kernel, device-tree, firmware, GPU, modem, camera and audio sources for a target phone.
- The actual partition map, boot-control mechanism and device-specific recovery/unbrick procedure.
- GitHub Linguist language byte counts could not be read through the connected GitHub fetch endpoint; no counts are asserted.
- Android NDK cross-build, AArch64 Linux build, QEMU phone-machine boot and physical-device validation have not been run for this new OS track.

## Ten-stage horizon

| # | Stage / outcome | Dependency and rationale | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect repo, ownership rules, mobile contracts, CI and absent helper scripts | Required before any edits | Repository tree and source/docs reviewed; existing boundaries captured | Git checkout unavailable in runtime; use authenticated GitHub repository reads | High | Verified |
| 2 | Establish a separate Linux OS track without changing Android/PWA claims | Existing companion is not a Linux OS | `mobile-dak/os/` architecture and README; parent README and roadmap point to the separate track | Avoid duplicate products; retain current companion release gates | High | Verified |
| 3 | Implement C11 AnthemBus v1 framing and exact-match capability grant primitive | First real service boundary; keep wire contract independent from daemon policy | 40-byte network-order header; 16 KiB payload bound; ABI/flags/ID/epoch/capability/reserved/length validation; expiring UID grants | CBOR body parsing and actual grant issuance remain caller/daemon responsibilities | High | Verified |
| 4 | Implement Linux peer credential and SOCK_SEQPACKET transport helpers; verify malformed and valid packets | Builds directly on stage 3 | `SO_PEERCRED`, one frame per `AF_UNIX/SOCK_SEQPACKET` packet; socketpair/identity/truncation tests; Debug + ASan/UBSan CTest | Host test is not a daemon, privilege boundary deployment or device test | High | Verified |
| 5 | Define a typed service manifest and Reaper policy contract for dependency graph, required/optional services, readiness, restart budgets and shutdown | Must exist before PID 1; policy ownership follows repository language router | JSON Schema, C11 contracts and negative-case source tests are committed; Reaper tree-walk/VM rerun has been queued after correcting the test-relative module path | No daemon integration claimed; latest Actions result not observed | Medium | In progress |
| 6 | Implement bounded `anthem-init` host-testable service graph validator and PID 1 execution skeleton | Depends on stage 5 manifest; avoid shell-string execution | C implementation and tests for DAG order, cycle rejection, required service failure, bounded restart, signal/shutdown path; no host service mutation in tests | Privileged mount/process actions remain gated; begin with plan/validation mode | Medium | Predicted |
| 7 | Implement the `anthem-bus` daemon/listener and typed CBOR dispatch against AnthemBus | Depends on stages 3–6 | Socket directory ownership/mode checks, authenticated peer, schema validation, grant lookup before dispatch, bounded client queues/timeouts, disconnect/revoke tests | No untrusted arbitrary methods; leave unimplemented capabilities denied | Medium | Predicted |
| 8 | Qualify one arm64 phone target and its firmware/kernel/device tree and recovery path | A real device is required before hardware integration | Exact model/codename, SoC/board revision, bootloader state, source/licence matrix, boot/recovery docs and signed-off unbrick procedure | Currently blocked: no target model or vendor sources provided; do not create generic flash scripts | Low | Blocked |
| 9 | Build device-specific Linux kernel/initramfs/rootfs and verified A/B update chain | Depends on stage 8 and working userspace services | Reproducible target build, verified boot chain, interrupted-update tests, inactive-slot verification and rollback proof | Vendor boot chains and partition layouts differ; use a target adapter, not generic names | Low | Blocked |
| 10 | Bring up hardware bridge, compositor/shell, package sandbox and validate physical install/recovery | Depends on kernel, target, services, permissions and signed image | Display/touch/audio/radio/camera/power test evidence; package signature and sandbox tests; physical install, update, rollback and recovery evidence | Many proprietary drivers may remain unavailable; report per-device support honestly | Low | Blocked |

## Verified commands and observed results

Host Debug build:
```sh
cmake -S mobile-dak/os -B build/anthem-os -DCMAKE_BUILD_TYPE=Debug -DDAK_ANTHEM_OS_BUILD_TESTS=ON
cmake --build build/anthem-os --parallel 2
ctest --test-dir build/anthem-os --output-on-failure
```
Observed result: CTest 1/1 passed.

ASan/UBSan build:
```sh
cmake -S mobile-dak/os -B build/anthem-os-sanitize -DCMAKE_BUILD_TYPE=Debug -DDAK_ANTHEM_OS_BUILD_TESTS=ON -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g" -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build/anthem-os-sanitize --parallel 2
ctest --test-dir build/anthem-os-sanitize --output-on-failure
```
Observed result: CTest 1/1 passed.

The commands were run against the implementation source staged for this branch in the task runtime. GitHub Actions CI has been wired for this job, but an Actions run is not marked passed until GitHub reports that result.

## Reforecast trigger

Refresh this horizon after the service contract is inspected, after each implementation/test milestone, and immediately if the target device or available firmware changes. Do not promote stages 8–10 until the required device-specific evidence exists.

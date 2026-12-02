# DAK Architectural Restructuring Program v1

**Status:** design baseline; implementation not yet claimed  
**Review basis:** repository tree and architecture/engineering agreements inspected on 2026-12-02

## Mission

Reorganize DAK around explicit ownership boundaries so that boot, privileged kernel mechanisms, Reaper policy, applications, host tooling and federation can evolve independently without weakening the boot or security contracts.

## Non-negotiable invariants

- Reaper owns system policy, service contracts, configuration, user-space behavior and orchestration.
- Pytyliki owns native boot, kernel, memory, processor, driver, device, interrupt, storage and other hardware-facing mechanisms.
- Existing C/C++ boot code and non-target tools remain bootstrap/compatibility material until a Reaper/Pytyliki replacement passes behavior and safety parity. Do not add product features to those paths as a shortcut.
- Kernel targets remain freestanding; host libraries, Qt, Python and GUI code never leak into privileged targets.
- Preserve boot handoff, Boot Info v1, ELF/linker layout, driver ABI, syscall, package and on-disk contracts unless a separately versioned migration is approved.
- Pinned peer repositories remain independent. A submodule or federation descriptor is not evidence that a kernel integration is executable.

## Observed structural baseline

The repository already separates `kernel/{arch,boot,core}`, `foundation/`, `boot/`, `applications/` and `desktop/`; it also has machine-readable layout/capability records under `.architecture/`, CMake, Reaper contract tests and QEMU-oriented boot scripts. The architecture documentation distinguishes the Stage 1 boot path from policy contracts and unfinished privileged subsystems.

## Target ownership map

| Boundary | Owns | Must not own |
|---|---|---|
| Firmware and bootstrap | entry, handoff validation, linker/image boundary | desktop policy or application services |
| Kernel architecture | CPU mode, descriptor/exception entry, architecture-specific primitives | host UI, package management |
| Kernel core | memory, scheduling, IPC, capability enforcement and device lifecycle mechanisms | high-level product policy |
| Reaper policy | service state machines, admission decisions, configuration and user-space orchestration | direct privileged instructions or bypasses of native capability checks |
| Applications and desktop | user interaction and application workflows | kernel internals and device-register access |
| Federation adapters | versioned snapshots, manifests and explicit IPC/ABI bridges | hidden cross-repository runtime dependencies |

Dependency direction: applications/desktop -> Reaper policy contracts -> versioned native contracts -> Pytyliki mechanisms. A lower layer never imports an upper layer. Shared data formats are versioned and validated at the boundary.

## Reconstruction sequence

1. **Inventory:** map every translation unit, `.rpr` module, build target, generated artifact, submodule and test to one owner; record current callers and dependency direction.
2. **Baseline:** record clean build, boot-image, QEMU, contract-test and security-test results before moving code.
3. **Seam definition:** specify ownership, inputs, outputs, effects, failure states and resource limits for each kernel/service boundary.
4. **Boundary extraction:** split one responsibility at a time; introduce narrow versioned interfaces instead of shared internal headers or global state.
5. **Policy/mechanism separation:** move decisions to Reaper and privileged execution to Pytyliki only when an executable replacement and parity test exist.
6. **Retirement:** delete compatibility code only after call-site, image, ABI and regression evidence proves it is unused and replaced.
7. **Measurement:** update `.architecture/repository-layout.v1.json`, capability registry and local architecture maps from the actual resulting tree.

## Priority seams

- Boot protocol and Boot Info v1 validation.
- Early memory/frame allocator ownership versus later page-table and reclaim responsibilities.
- Kernel architecture primitives versus portable kernel policy.
- Driver descriptor/ABI versus device discovery and privileged enforcement.
- Desktop host shell versus future kernel-owned session/compositor claims.
- Federation snapshot ingestion versus trusted native execution.

These are investigation targets, not claims that all listed capabilities are currently implemented.

## Acceptance gates

- No dependency cycle across kernel, policy, host and federation layers.
- Every privileged entry point has an explicit caller, capability, bounds check and failure contract.
- Boot image, linker checks, native tests, Reaper contract tests and QEMU checks pass on the same reviewed revision.
- Kernel binaries contain no hosted/GUI dependencies.
- Layout/profile/capability records and docs match real paths and maturity.
- Every migration has a rollback point and preserves prior behavior or documents a versioned behavior change.

## Explicitly out of scope

No mass rename, directory shuffle, speculative microkernel decomposition, change to boot protocol, or declaration of scheduler/IPC/compositor/device support without executable evidence.

# Reaper-native host-tool migration contract

**Status:** planning contract; Python cutover is not complete.  
**Target:** Reaper for portable policy and orchestration; C11/C++/Rust for kernel, boot, drivers and host-platform APIs.

## Scope

The DAK kernel and boot path remain native. Reaper is not a kernel runtime and must not be introduced into early boot, interrupt context or privileged kernel code. Migrate Python build tools, host-side CLIs, audit/report tools, image/driver metadata tooling and desktop automation by behavior. Platform-specific APIs remain in small native adapters with versioned interfaces.

## Target architecture

- Reaper owns declarative system contracts, image plans, driver manifests, compatibility policy, validation, deterministic report generation and workflow orchestration.
- C11 owns boot, kernel, memory, scheduler, syscall, device and low-level host interfaces.
- C++/Qt remains the native desktop/UI layer where already used.
- Reaper-to-native calls use a versioned C ABI or bounded JSON interchange. The host must grant filesystem/process/device capabilities explicitly.
- No host Python runtime is required for building, testing, packaging or auditing a DAK release.

## Required migration gates

1. Inventory every Python package, CLI, optional extra, desktop launcher, generator, workflow action and test.
2. Separate portable policy from OS-bound code; preserve Windows, Linux, macOS and target-architecture differences in native adapters.
3. Port each validator and report command to Reaper modules with fixture-based tests; port OS calls to native C/C++/Rust.
4. Preserve safe defaults: read-only inspection remains read-only; privileged actions require explicit authorization and auditable preflight.
5. Build DAK from a Python-absent environment. Test boot artifacts, native desktop, scripts, manifests and checksums.
6. Remove Python dependencies, installers and packaged runtimes only after their replacement paths pass.

## Definition of done

Python is not needed in a clean host build, developer verification, image generation, driver/package inspection or desktop release. The kernel itself remains native and does not depend on Reaper or any managed runtime during early boot.

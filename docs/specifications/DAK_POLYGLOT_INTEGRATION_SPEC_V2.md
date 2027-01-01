> **Authority:** This is a subordinate integration contract. Portfolio priority, sequence and status are controlled exclusively by the [sovereign roadmap](../SOVEREIGN-ROADMAP.md). This document defines integration details only and does not create a competing implementation order.

# DAK Polyglot Integration Specification v2

**Status:** additive SDK foundation, not a claim of completed OS or device support.  
**Canonical owner:** Ivan-VHS/DAK/polyglot  
**ABI:** VHS Polyglot ABI v1 remains compatible; Duck Platform ABI v2 is additive.

## What this increment implements

1. A stable C11 ABI v2 with versioned/size-tagged descriptors, bounded module identifiers and version strings, required/optional capability masks, bounded buffer descriptors and event envelopes.
2. Capability attenuation: required capabilities must already be granted; optional capabilities are enabled only by intersecting with the granted mask.
3. Native C++ convenience wrapper and a Rust FFI crate. C# P/Invoke, Python ctypes, TypeScript wire types and Lua wire validation are supplied for host-side integration.
4. C and C++ ABI regression tests, Python native ABI tests, 44-row language ownership matrix and a strict matrix validator.
5. An opt-in root CMake target so this SDK can be composed with the canonical Duck build without being forced into unrelated host-only or freestanding build profiles.

This increment does not add a general plugin loader, sandbox, kernel extension mechanism, device driver, bootloader, CPU context switch, scheduler, syscall entry, filesystem driver, network interface driver, native GPU backend or universal compiler. A binding being present does not imply that the corresponding language has a freestanding Duck target.

## Language ownership and execution boundary

The complete 44-component matrix is in polyglot/duck-language-matrix.v1.json. It is generated from the two requested tables and preserves the requested primary/additional language pairings. Each row starts as not_assessed, with an empty verified_targets list.

The stable boundary is a versioned C ABI for compatible hosted modules and native services. C++ objects, Rust trait objects, managed references, Python objects, Lua tables, QML values, shader objects and Reaper values never cross the ABI directly. Each side marshals fixed-width data into the shared contract. The kernel remains freestanding and does not load hosted runtimes.

- C11 owns the canonical ABI and low-level bridge.
- C++ wraps the C ABI for the native desktop, renderer and game-runtime domains.
- Rust and C# use FFI/P/Invoke at explicitly hosted boundaries; their kernel use requires separately qualified no-std/freestanding or NativeAOT targets.
- Python and Pytyliki remain host tooling/build/test surfaces, not kernel execution languages.
- TypeScript and Lua are user-space wire-contract/scripting surfaces; neither is a privilege boundary.
- Reaper retains language/compiler semantics and Duck policy ownership. A real native Reaper binding is gated on the Reaper compiler's supported DABI64 call interface and differential ABI tests.
- Assembly remains architecture-specific boot/CPU glue. GLSL is shader input to a verified graphics backend; it is not a host ABI peer. Odin, Zig, Dart and QML require their own pinned toolchain and adapter evidence before a row may advance.

## Promotion rules

| State | Minimum evidence |
|---|---|
| not_assessed | Work has not been evaluated against a named target. |
| specified | Versioned contract, owner, failure behavior and limits exist. |
| implemented | Executable implementation exists in its declared runtime. |
| tested | Positive, negative, boundary and failure tests pass on named targets. |
| integrated | The implementation is linked into the owning Duck product path and an end-to-end test exercises it. |
| release_verified | Reproducible release evidence exists for named hardware/emulator and software versions. |

A directory, language name in a manifest, successful host build, mocked backend or GUI preview cannot promote a hardware feature to implemented, integrated or release_verified.

## Hardware-support evidence required

Support must be recorded per target rather than stated as universal. At minimum each release profile identifies:

- CPU vendor/family/model, required instruction set, boot mode, firmware version and CPU topology;
- motherboard/platform chipset and firmware handoff implementation;
- PCI vendor/device/subsystem IDs, class codes, BAR layout and interrupt mode for every supported device;
- exact USB host-controller IDs and device classes, NVMe controller IDs/queue features, storage media and filesystem format/version;
- exact GPU vendor/device/revision, firmware, backend API/version, memory limits, display connector/mode and acceleration features;
- QEMU version/machine model/firmware configuration separately from each physical-machine validation;
- test artifact, commit SHA, compiler/toolchain versions, test result and known limitations.

A driver family is not supported merely because a PCI class or generic abstraction exists. Unrecognized hardware must remain unavailable or use an explicitly tested fallback; it must not be presented as accelerated or functional by assumption.

## Next implementation order

1. **ABI and toolchains:** finish C/C++/Rust/C# ABI conformance; add continuous tests for TypeScript/Lua and Reaper call generation; pin compiler versions and target triples.
2. **Boot and CPU:** one named x86_64 BIOS/UEFI handoff, exception/interrupt paths, APIC timer, context save/restore, preemption and a first isolated user process.
3. **Memory and syscall:** physical/virtual allocator integration, page tables, TLB invalidation, safe user copy, DABI64 entry/return and capability enforcement at every privileged call.
4. **Device fabric:** PCI enumeration, resource ownership, DMA/IOMMU contracts and individual USB/NVMe/GPU driver implementations with hardware IDs and test rigs.
5. **Graphics and Mora:** display hotplug, input routing, compositor/window lifecycle, accessibility, CPU fallback and one separately qualified GPU backend. GPU acceleration remains optional until fallback and recovery are reliable.
6. **Services and applications:** VFS/block storage, network service, process/service supervisor, package verification and Mora application integration behind versioned IPC.

The current SDK is a reusable contract foundation for those workstreams, not a shortcut around them.

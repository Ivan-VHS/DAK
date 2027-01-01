# Duck Layer Language Matrix v1

**Contract:** `duck.layer-language-matrix/v1`  
**Status:** language allocation and evidence-gate implementation  
**Owner:** DAK repository  
**Native anchor:** `foundation/layer_matrix.c` / `foundation/layer_matrix.h`

## Purpose

This contract records the requested language allocation for all 19 core Duck layers and 25 detailed graphics/Mora subsystems (44 stable catalogue IDs total) and provides an allocation-free C11 evidence classifier. The detailed GUI rows extend the v1 registry append-only; existing IDs and the v1 profile/evidence ABI remain unchanged. It does not claim that all listed languages already compile every subsystem, that all listed source files exist, or that every device is supported.

The matrix covers two related allocations and keeps two separate questions:

1. **Which languages are assigned to a layer?** The table below is the intended
   allocation.
2. **What has been proven for a specific layer and target?** The C11 classifier
   derives maturity only from explicit evidence bits supplied by trusted build
   and test infrastructure.

A source file, language catalogue entry, UI control, policy decision, mock,
metadata record or successful host build is not sufficient evidence of a
working OS subsystem.

## Intended language allocation

| Duck layer | Primary language(s) | Supporting language(s) |
|---|---|---|
| Bootloader | Assembly | C |
| CPU modes and context switching | Assembly | Reaper |
| HAL | C11 | Reaper |
| Monolithic kernel | Reaper | C11 |
| Microkernel components | Reaper | Rust |
| Scheduler | Reaper | C11 |
| Memory manager | Reaper | C11, Assembly |
| System calls | Reaper | Assembly |
| USB, PCIe and NVMe | C11, Rust | Reaper |
| GPU drivers | C, Rust | Assembly |
| Filesystems | Reaper | C11 |
| Network stack | Reaper, Rust | C11 |
| Processes and services | Reaper, Rust | C++ |
| Compositor and window manager | C++ | Rust |
| Mora Desktop | C++ | Reaper |
| System utilities | Pytyliki | Reaper |
| Build and test | Pytyliki | Python |
| Game runtime | C++ | Rust |
| AI infrastructure | C++, Rust | Python |

The catalogue in `foundation/layer_matrix.c` is the compiled, fixed-width
representation of both tables. The API returns immutable records and performs
no allocation, host I/O, device access or code loading.


## Detailed graphics and Mora subsystem allocation

The second user-provided table is represented by IDs 20–44 in the same registry. These are decomposed implementation modules under the corresponding core layers, not separate desktop/session owners. In particular, the aggregate “Compositor and window manager” entry remains a summary boundary; the detailed Compositor and Window Manager rows define their respective implementation contracts without creating a second Mora shell.

| Component | Primary | Additional |
|---|---|---|
| GPU abstraction layer | C11 | C++, Reaper |
| Display manager | Rust | C11 |
| Graphics renderer | C++ | Rust, Zig |
| 2D rendering engine | C++ | Rust |
| 3D rendering engine | C++ | Rust, Odin |
| Compositor | Rust | C++, C11 |
| Window manager | Rust | Reaper, C++ |
| Mora desktop shell | Reaper | C++, TypeScript |
| Desktop widgets | C++ | Reaper, QML |
| Animation engine | C++ | Rust, Dart |
| Theme engine | Reaper | TypeScript |
| Font engine | C | C++ |
| Input manager | C11 | Rust |
| Touchscreen manager | C11 | Rust |
| Accessibility engine | C++ | Rust |
| Notification center | Reaper | C++ |
| Settings center | Reaper | C#, C++ |
| File manager | C++ | Reaper |
| System monitor | C11 | Rust |
| Application launcher | Reaper | C++ |
| App SDK | Reaper | C, C++ |
| GUI scripting | Lua | Reaper |
| UI automation | Python | Reaper |
| Visual effects | C++ | GLSL, Odin |
| 3D desktop | C++ | Rust, Odin |

The full fixed catalogue contains 44 IDs: the original 19 core layers plus these 25 detailed modules. Existing IDs 1–19 retain their numeric values. Language enum values for Zig, Odin, QML, Dart, TypeScript, GLSL, C# and Lua are appended after the original v1 values and do not renumber any existing language identifier.

### Execution domains and privilege boundaries

- GPU abstraction, display, renderers, compositor, input and visual effects are user-space/device-boundary modules. Actual command submission, DMA, display modesetting and interrupts require native device implementations and per-device qualification.
- Window management, Mora shell, themes, widgets, notifications, settings and launcher are user-space components. Reaper remains the owner of session and system policy; C++/Rust modules do not create competing desktop sessions.
- Font, file manager, accessibility, animation and widgets are user-space libraries/services; they cannot claim kernel or hardware support merely because the module is registered.
- GUI scripting is Lua hosted by the controlled user-space app runtime. UI automation and Python remain host-tooling/automation paths unless a separately reviewed and bounded Duck user-space runtime is introduced. Python is not part of the freestanding kernel.
- The 3D renderer, visual effects and 3D desktop may use GPU-specific paths, but each accelerated feature must have a working software fallback or be marked unavailable when the required device feature is absent.

## Repository ownership and execution boundaries

This target matrix supplements the existing DAK language profile; it does not
override `.vhs/language-profile.v1.json`, the VHS Language Fabric or DAK's
repository ownership rules.

- **Reaper** is the canonical language for system policy, service contracts,
  source-level decisions and orchestration. Its current hosted/reference and
  partial native compiler capabilities do not prove a freestanding kernel
  backend. `contracts/targets/dak-kernel.v1.json` continues to mark the
  freestanding Reaper kernel target as `planned` until its compiler, object,
  linker, ABI and emulator gates pass.
- **Pytyliki** owns bounded native mechanisms and hardware-facing operations
  under DAK's policy and capability enforcement. DAK owns the OS-specific
  integration and enforcement code.
- **C11/C17 and Assembly** remain valid native implementation and bootstrap
  boundaries while migration parity is incomplete. Preserve existing boot,
  syscall, driver, storage and DABI64 contracts.
- **Rust and C++** are target-specific implementation choices, not evidence of
  an installed compiler, a stable cross-language ABI or a working device
  driver. Each interop boundary needs an explicit ABI and conformance tests.
- **Python** remains host-side tooling or bounded user-space infrastructure;
  it is not implicitly available in the freestanding kernel.

In particular, policy code must not be mistaken for a hardware mechanism:
selecting a task is not a context switch; describing an MMIO range is not
mapping a device; validating a USB descriptor is not running an xHCI controller;
and a GPU capability record is not command submission or display acceleration.

## Evidence and maturity gates

`dak_layer_matrix_assess()` accepts a bit mask produced by the build/test
pipeline. It is deliberately a classifier, not a privilege or capability
broker. The caller must authenticate the evidence provenance before using the
result in CI, packaging or release decisions.

| Maturity | Required evidence |
|---|---|
| `specified` | Layer exists in the fixed matrix; no source evidence is claimed. |
| `source-present` | `SOURCE` |
| `contract-tested` | `SOURCE`, `CONTRACT`, `BUILD`, `TEST` |
| `integrated` | Above plus `ABI` and `SAFETY` |
| `target-tested` | Above plus target-specific `TARGET` evidence (emulator or native target, as applicable) |
| `hardware-qualified` | `target-tested` plus physical-hardware evidence for layers marked hardware-dependent |

Evidence flags are intentionally distinct:

- `SOURCE`: the source revision and its ownership are known.
- `CONTRACT`: the versioned contract and compatibility rules are checked.
- `BUILD`: the relevant target artifact was built with its pinned toolchain.
- `TEST`: focused positive, negative, boundary and regression tests passed.
- `ABI`: the actual calling convention, object layout and cross-language boundary were checked.
- `TARGET`: the feature ran on the stated emulator or intended target profile.
- `HARDWARE`: the exact physical hardware profile was exercised; emulation does not set this bit.
- `SAFETY`: resource bounds, privilege checks, failure handling and recovery were tested.

The classifier rejects unknown evidence bits and unknown layer IDs. It never
promotes a hardware-dependent layer to `hardware-qualified` without both all
target gates and the physical-hardware bit. Hardware evidence alone cannot
skip source, contract, build, test, ABI or safety gates.

## Build and test

The layer matrix is part of the root CMake/CTest graph:

```sh
cmake -S . -B build/layer-matrix -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build/layer-matrix --target dak_layer_matrix_tests --parallel
ctest --test-dir build/layer-matrix -R dak-layer-matrix-contracts --output-on-failure
```

The focused test checks all 44 stable IDs, their language assignments,
unknown-input rejection, evidence promotion order and hardware qualification
rules. It is a host contract test; it does not emulate or qualify the kernel.

## Work still required for full platform support

This matrix is a control and verification boundary, not an implementation of
all 44 registered components. Full support still requires, at minimum:

1. A pinned freestanding Reaper backend with fixed-width types, aggregates,
   pointers/slices, effects, ownership, atomics, assembly ABI, ELF relocations,
   linker sections and debug information, followed by a reproducible x86-64
   boot artifact and QEMU evidence.
2. Real CPU exception/interrupt entry and context-switch assembly tied to the
   same scheduler, address-space and DABI64 invariants.
3. Platform-specific HAL, APIC/GIC, IOMMU, USB xHCI, NVMe, AHCI, network and GPU
   controller implementations, including DMA/IRQ ownership, reset, timeout,
   hotplug, suspend/resume and rollback.
4. Native VFS/filesystem backends, a complete TCP/IP implementation and
   process/service lifecycle wired to the kernel's real mechanisms rather
   than policy-only Reaper modules.
5. A native compositor and Mora session running on Duck, not merely under a
   host desktop or browser preview.
6. Versioned and tested C/Reaper/Rust/C++/Pytyliki/Python interop adapters,
   deterministic builds, target-specific conformance and hardware qualification.

Until those gates pass, the corresponding layer must remain at its evidence-
backed maturity. The goal is to make unsupported states visible and prevent
claims of universal hardware support that the repository cannot yet prove.


## Desktop, graphics and UI language allocation

The same append-only catalogue also records the requested desktop/graphics
allocation. These entries have stable IDs 20–44 and use the same versioned
profile and evidence API as the original 19 system layers.

| Desktop / graphics subsystem | Primary language(s) | Supporting language(s) |
|---|---|---|
| GPU abstraction layer | C11 | C++, Reaper |
| Display Manager | Rust | C11 |
| Graphics Renderer | C++ | Rust, Zig |
| 2D Rendering Engine | C++ | Rust |
| 3D Rendering Engine | C++ | Rust, Odin |
| Compositor | Rust | C++, C11 |
| Window Manager | Rust | Reaper, C++ |
| Desktop Shell Mora | Reaper | C++, TypeScript |
| Desktop Widgets | C++ | Reaper, QML |
| Animation Engine | C++ | Rust, Dart |
| Theme Engine | Reaper | TypeScript |
| Font Engine | C | C++ |
| Input Manager | C11 | Rust |
| Touchscreen Manager | C11 | Rust |
| Accessibility Engine | C++ | Rust |
| Notification Center | Reaper | C++ |
| Settings Center | Reaper | C#, C++ |
| File Manager | C++ | Reaper |
| System Monitor | C11 | Rust |
| Application Launcher | Reaper | C++ |
| App SDK | Reaper | C, C++ |
| GUI scripting | Lua | Reaper |
| UI automation | Python | Reaper |
| Visual Effects | C++ | GLSL, Odin |
| 3D Desktop | C++ | Rust, Odin |

The added language identifiers are descriptive source-allocation metadata. They
do not install a Zig, Odin, TypeScript, QML, Dart, GLSL, Lua or .NET toolchain,
nor do they assert that a source adapter or native runtime is present. Each
language crossing still requires the appropriate ABI, compiler/toolchain
pinning, source mapping, diagnostics, dependency checks and conformance tests.
The `physical_hardware_required` flag identifies layers whose final
`hardware-qualified` maturity also needs physical-device evidence; it does
not mark those layers as currently qualified.

The extension is append-only: existing IDs 1–19, language identifiers 1–8,
structure layouts and evidence bits remain unchanged. New layer and language
identifiers are appended without changing the v1 record layout.

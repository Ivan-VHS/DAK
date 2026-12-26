# Duck platform language map v1

**Status:** architecture target map; not a blanket claim of implementation or hardware support.

## Purpose and evidence model

This document records the requested language placement for Duck's kernel, platform, graphics and Mora experience. It separates three independent questions:

1. **Ownership:** which language is intended to express a subsystem's policy and orchestration.
2. **Implementation:** which source files and native mechanisms currently exist in this repository.
3. **Qualification:** which build, host test, emulator path or physical device has actually been exercised.

A language appearing in a table, a source file, a parser, a UI surface or an installed compiler does not prove that a subsystem executes natively. A capability may be advertised as supported only when its required adapter, ABI, build target, tests and target-specific evidence exist.

Duck remains one modular-monolith operating system with a single kernel and a separate user-space service/session layer. The rows labelled as microkernel components describe isolated components and service boundaries; they do not create a second kernel or weaken kernel/user-space privilege boundaries. Mora is the only desktop shell.

## Requested system language map

| Duck layer | Primary language | Additional language |
| --- | --- | --- |
| Bootloader | Assembly | C |
| CPU modes and context switching | Assembly | Reaper |
| HAL | C11 | Reaper |
| Monolithic kernel policy | Reaper | C11 |
| Isolated kernel/service components | Reaper | Rust |
| Scheduler policy | Reaper | C11 |
| Memory policy | Reaper | C11, Assembly |
| System-call policy | Reaper | Assembly |
| USB, PCIe and NVMe | C11 / Rust | Reaper |
| GPU drivers | C / Rust | Assembly |
| Filesystem policy | Reaper | C11 |
| Network policy | Reaper / Rust | C11 |
| Processes and services | Reaper / Rust | C++ |
| Compositor and Window Manager | C++ | Rust |
| Mora Desktop | C++ | Reaper |
| System utilities | Pytyliki | Reaper |
| Build and testing | Pytyliki | Python |
| Game runtime | C++ | Rust |
| AI infrastructure | C++ / Rust | Python |

## Requested graphics and GUI language map

| Subsystem | Primary language | Additional language |
| --- | --- | --- |
| GPU abstraction layer | C11 | C++, Reaper |
| Display Manager | Rust | C11 |
| Graphics Renderer | C++ | Rust, Zig |
| 2D Rendering Engine | C++ | Rust |
| 3D Rendering Engine | C++ | Rust, Odin |
| Compositor | Rust | C++, C11 |
| Window Manager | Rust | Reaper, C++ |
| Mora Desktop Shell | Reaper | C++, TypeScript |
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

## Repository ownership contract

The current checked-in repository contract remains authoritative while this target map is adopted incrementally:

- Reaper owns new OS policy, service contracts and orchestration. Reaper source in this repository remains OS-owned source; the Reaper compiler/toolchain remains owned by the Reaper repository.
- Pytyliki owns qualified bounded native mechanisms and target-specific execution services. Duck owns their operating-system integration and capability enforcement.
- C11/C17 and Assembly remain valid implementation languages at established native, boot and architecture boundaries. Existing ABIs, boot handoff, syscall contracts and on-disk formats are preserved.
- C++, Rust, Zig, Odin, Lua, Dart, TypeScript, QML, C# and Python are not interchangeable runtime modes. Each additional language requires a concrete owner, pinned toolchain, versioned adapter/ABI where it crosses a boundary, resource/security policy and executable conformance evidence.
- Imported or inspected code is never auto-executed. Foreign-language applications may run only as explicitly launched, separately supervised user-space processes; in-process or semantic integration requires a qualified adapter.

This map does not replace `.vhs/language-profile.v1.json`, the VHS Language Fabric contract, or the repository's local build and security rules. Changing those ownership rules requires a separate versioned migration with parity evidence.

## Support maturity

Use these states in implementation records and user-visible capability claims:

| State | Meaning |
| --- | --- |
| `specified` | A versioned design or interface exists; no implementation is implied. |
| `source-present` | Relevant source exists; it may not be part of a build target. |
| `host-tested` | Deterministic tests exercise the component on a host; no device claim is implied. |
| `integrated` | The component is built and connected to its real owning subsystem and ABI. |
| `target-qualified` | The exact firmware, architecture, hardware/emulator profile and end-to-end path have passed. |

The strongest evidenced level must be recorded per subsystem. Do not promote a whole device family based on a generic parser, a simulated callback or one QEMU machine profile.

## Current xHCI ring foundation

This change adds a bounded C11 ring core for one xHCI command/transfer producer segment and one event-ring consumer segment:

- fixed 16-byte TRB layout;
- checked power-of-two ring sizes, alignment and DMA-address range arithmetic;
- reserved Link TRB with Toggle Cycle handling for producer rings;
- Cycle-bit publication ordering and producer-side capacity/reclaim accounting;
- event dequeue phase tracking, acquire ordering and dequeue-address reporting;
- malformed input, full queue, empty queue, wraparound, phase transition and aliasing regression tests.

The caller still owns DMA allocation/mapping, cache maintenance for non-coherent platforms, MMIO mapping, controller reset/run, interrupter setup, doorbells, slot/endpoint contexts, USB enumeration, transfer scheduling, completion-to-request matching and device recovery. This ring core is not an operational USB host-controller driver and does not qualify a physical USB device.

## Remaining hardware and graphics gates

Before claiming complete device support, Duck needs end-to-end implementations and evidence for the relevant hardware generation, including controller startup and reset, DMA/IOMMU safety, interrupt routing, endpoint/queue state, timeout and hot-unplug recovery, and data-integrity tests. NVMe additionally needs admin/I/O queue bring-up and a block-I/O integration; GPU acceleration needs a device-specific command submission, memory management, synchronization and reset path. PCIe enumeration and class recognition alone do not establish any of those data paths.

For graphics, a CPU framebuffer compositor is a useful fallback foundation, not proof of GPU acceleration, multi-monitor management, vblank pacing, surface page ownership or a fully integrated Mora native session. Each layer advances only when it has an executable contract and an integration test.

## Verification commands

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The xHCI unit can also be compiled independently with a strict C11 compiler. A passing host test establishes only the ring algorithm and bounds exercised by that test; it is not a hardware qualification result.

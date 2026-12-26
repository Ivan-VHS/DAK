# Duck language target alignment v1

**Status:** architecture alignment proposal; not implementation or release evidence  
**Scope:** reconcile the requested subsystem/language matrix with Duck's existing language-ownership contracts.

## 1. Governing rule

The requested language tables are treated as desired implementation choices, not as proof that every compiler, runtime, ABI adapter or device driver is already integrated. The normative repository contract remains:

- **Reaper** owns OS policy, service contracts, lifecycle decisions and orchestration.
- **Pytyliki / KREMNIY** owns qualified native mechanisms, target-specific execution, privileged memory and device operations.
- **Duck** owns OS-specific integration, ABI enforcement, privilege checks, driver policy and product behavior.
- **C** remains the implementation anchor where the repository language profile requires a native implementation file; the C standard is inherited from the target and must not be silently downgraded.
- **Assembly** is limited to architecture-defined boot, entry, interrupt and context-switch boundaries.
- **C++/Qt, Python, TypeScript, Lua, QML and other host technologies stay in their declared host/user-space boundaries.** Their presence does not grant kernel, firmware, DMA, MMIO or driver privileges.

This alignment does not supersede `.vhs/language-profile.v1.json`, `AGENTS.md`, DABI64, the Reaper/Pytyliki interface or any existing boot, syscall, storage or driver ABI.

## 2. System-layer mapping

| Requested Duck layer | Requested languages | Canonical Duck ownership and boundary |
| --- | --- | --- |
| Bootloader | Assembly, C | Pytyliki/native boot mechanism; Duck owns handoff validation and image composition. Assembly is architecture-specific; C is bootstrap support. |
| CPU modes and context switching | Assembly, Reaper | Pytyliki owns privileged CPU state and switch mechanics; Reaper expresses task policy. |
| HAL | C11, Reaper | Pytyliki owns target mechanisms; Duck owns versioned HAL/driver contracts; Reaper owns policy. |
| Monolithic kernel | Reaper, C11 | One kernel product with strict privilege boundaries: Reaper policy plus qualified native implementation. C standard follows each existing target. |
| Microkernel components | Reaper, Rust | Reaper owns service policy and contracts. Rust is not an automatic kernel runtime; any Rust component requires a versioned adapter, ownership model and conformance evidence. |
| Scheduler | Reaper, C11 | Reaper owns scheduling policy; Pytyliki/native code owns timer, run queue and context-switch mechanism. |
| Memory manager | Reaper, C11, Assembly | Reaper owns allocation/mapping policy; Pytyliki/native code owns page tables, frames, TLB and architecture entry points. |
| System calls | Reaper, Assembly | Reaper defines typed requests and service semantics; Duck/Pytyliki validates and implements the fixed-width syscall ABI. Assembly is only the architecture entry path. |
| USB, PCIe, NVMe | C11, Rust, Reaper | Pytyliki/native driver mechanism; Duck validates driver ABI, DMA ownership, IOMMU and capabilities; Reaper controls admission and lifecycle. Rust requires a qualified native adapter. |
| GPU drivers | C, Rust, Assembly | Pytyliki/native driver mechanism and Duck-owned driver ABI. GPU resource validation is not a vendor driver; MMIO, DMA, firmware and queue submission require target evidence. |
| Filesystems | Reaper, C11 | Reaper owns mount/access policy and service contract; native mechanisms own on-disk parsing, block I/O, journaling and crash recovery. |
| Network stack | Reaper, Rust, C11 | Reaper owns endpoint/firewall/service policy; Pytyliki/native mechanisms own packet and NIC paths. Additional language backends require adapter conformance. |
| Processes and services | Reaper, Rust, C++ | Reaper owns lifecycle and capability policy; native code owns process/address-space/IPC mechanisms; C++ remains user-space/host unless explicitly qualified. |
| Compositor and Window Manager | C++, Rust | Mora is the single desktop/session shell. Host renderer code is not a native kernel session. A native Duck compositor requires DABI64, input, GPU and process-isolation evidence. |
| Mora Desktop | C++, Reaper | Reaper owns shell policy/contracts; C++/Qt is a host/native desktop presentation surface until target-native session evidence exists. |
| System utilities | Pytyliki, Reaper | Pytyliki supplies bounded native mechanisms; Reaper owns command policy and orchestration. Privileged actions remain capability-gated. |
| Build and testing | Pytyliki, Python | Pytyliki owns qualified native toolchain mechanisms; Python is bounded host automation and test orchestration, not a shipped kernel dependency. |
| Gaming runtime | C++, Rust | User-space runtime behind DuckBridge and explicit manifests/capabilities. No direct kernel or device authority. |
| AI infrastructure | C++, Rust, Python | User-space services/workers with resource quotas and sandboxing. Python remains a host/service boundary unless a qualified target runtime is documented. |

## 3. Graphics and desktop mapping

| Requested subsystem | Requested languages | Canonical Duck ownership and boundary |
| --- | --- | --- |
| GPU abstraction layer | C11, C++, Reaper | Versioned C ABI/resource contract; Reaper policy; C++ host adapters only through the contract. |
| Display Manager | Rust, C11 | Duck service contract and capability policy; Rust requires an approved adapter. Native display modesetting remains Pytyliki-owned. |
| Graphics Renderer | C++, Rust, Zig | Host/user-space renderer. Zig and Rust require compiler, adapter and conformance proof before integration claims. |
| 2D Rendering Engine | C++, Rust | User-space renderer behind the graphics ABI; no privilege escalation through rendering code. |
| 3D Rendering Engine | C++, Rust, Odin | User-space backend; Odin is an unqualified candidate until a bounded adapter and runtime evidence exist. |
| Compositor | Rust, C++, C11 | Mora session/compositor contract; native frame/presentation mechanism is separately owned and tested. |
| Window Manager | Rust, Reaper, C++ | Reaper owns window policy and lifecycle; host presentation can use C++; Rust is adapter-gated. |
| Desktop Shell Mora | Reaper, C++, TypeScript | Reaper owns shell behavior/contracts; C++ is host-native presentation; TypeScript is a host/web surface only. |
| Desktop Widgets | C++, Reaper, QML | Shared Mora widget contract; C++/QML host widgets do not imply kernel GUI support. |
| Animation Engine | C++, Rust, Dart | User-space frame/timing engine; Rust/Dart require toolchain and cross-backend evidence. |
| Theme Engine | Reaper, TypeScript | Reaper owns theme schema/policy; TypeScript may render host/web previews only. |
| Font Engine | C, C++ | Native font parsing/rasterization with bounded input and memory; preserve the existing C ABI where used. |
| Input Manager | C11, Rust | Native input contracts and device drivers; Rust requires an approved adapter. |
| Touchscreen Manager | C11, Rust | Device-specific native mechanism and calibrated input contract; hardware evidence is required. |
| Accessibility Engine | C++, Rust | User-space semantic/accessibility service; language adapters cannot bypass process boundaries. |
| Notification Center | Reaper, C++ | Reaper owns policy, permission and routing; C++ is presentation only. |
| Settings Center | Reaper, C#, C++ | Reaper owns settings schema and policy; C#/C++ are versioned host adapters, not kernel policy owners. |
| File Manager | C++, Reaper | Reaper-owned filesystem/service contracts; C++ host UI consumes validated handles. |
| System Monitor | C11, Rust | Native telemetry interface with privacy/resource limits; Rust adapter required. |
| Application Launcher | Reaper, C++ | Reaper owns manifests, authority and launch policy; C++ presents the catalogue. |
| App SDK | Reaper, C, C++ | DABI64 is the stable boundary; language-specific SDKs must share ABI fixtures and capability semantics. |
| GUI scripting | Lua, Reaper | Lua is an optional user-space scripting adapter only; inspect-first, sandboxed execution and explicit grants. |
| UI automation | Python, Reaper | Python is host automation; Reaper owns system policy. Automation cannot manufacture privileged capabilities. |
| Visual Effects | C++, GLSL, Odin | User-space render passes/shaders; shader validation, bounded compilation and target support are separate gates. |
| 3D Desktop | C++, Rust, Odin | User-space Mora presentation; actual native session depends on compositor, input, GPU, process and recovery evidence. |

## 4. Evidence required before claiming language support

A language name, source file, parser, manifest entry or compiler installed on a developer workstation is not integrated support. Each language/subsystem pair must progress independently through:

1. **Specified:** versioned ownership, ABI, data model, error model and resource budget.
2. **Compiled:** pinned compiler/toolchain builds the exact target and source set in CI.
3. **Adapted:** a narrow adapter defines calling convention, types, ownership, panic/exception behavior, memory model and cancellation.
4. **Conformant:** shared positive, negative, malformed-input, resource-exhaustion and ABI-layout fixtures pass.
5. **Integrated:** the real Duck service/kernel/desktop consumes the adapter through its authoritative contract.
6. **Target-verified:** QEMU or physical hardware evidence identifies architecture, firmware, device, driver version and test path.
7. **Release-verified:** reproducible artifact, provenance, rollback and release tests pass for the declared target.

These states are per feature. One passing test does not promote an entire language or subsystem.

## 5. Hardware and privilege gates

- USB, PCIe and NVMe support requires enumeration, device matching, queue/interrupt behavior, DMA mapping/synchronization, cancellation, reset and hot-unplug tests.
- GPU driver support requires an actual device backend, firmware provenance, memory pinning, queue/fence semantics, preemption or reset behavior and device-loss recovery. A host reference backend or resource validator is not a hardware driver.
- Filesystem support requires hostile-image parsing, overflow/path checks, crash-consistency tests and recovery evidence.
- Network support requires malformed-packet, isolation, teardown and resource-exhaustion tests.
- A native Mora session requires a real Duck process/service/display/input path; a browser preview or host Qt process is not proof of that session.
- Imported code is inspection-only by default. No language adapter may auto-execute source or bypass Capability Ledger, service supervision, sandboxing or explicit user authority.

## 6. First implemented vertical slice in this change

This change wires the existing C11 kernel GPU resource core into the root CMake test graph and adds a checked device-shutdown lifecycle. It tests in-flight fence checks, no-release-on-busy/error behavior, generation handles, command bounds and retry after a backend release failure.

It does **not** add NVIDIA/AMD/Intel drivers, Vulkan/DX12 kernel backends, MMIO/DMA code, Rust support, a native GPU scheduler or a target-native compositor. Those remain separate implementation and hardware qualification tasks.

## 7. Build and test

From the repository root:

```sh
cmake --preset dak-stage1
cmake --build --preset dak-stage1-host
ctest --preset dak-stage1-tests
```

The new test is named `dak-kernel-gpu-core-lifecycle`. A successful host test verifies the bounded resource contract only; it is not hardware or boot evidence.

# DAK Language Architecture v1

**Contract:** `dak.language-architecture/v1`  
**Status:** normative architecture and implementation target; not evidence that planned kernel subsystems are shipped  
**Baseline reviewed:** 2026-12-02  
**Primary target:** x86-64 (Intel/AMD); Elbrus remains a separately qualified compatibility track

## 1. Purpose

DAK needs one coherent programming and execution model across boot, kernel, memory, scheduling, system services, device backends, graphics, audio and the build pipeline. The model must not collapse those responsibilities into one unbounded runtime or create three competing general-purpose languages.

This contract assigns distinct ownership to:

- **Reaper** — source-language semantics, typed system policy, orchestration, service and application behavior, build descriptions and verifiable requests.
- **Pytyliki** — native system mechanisms, target-specific execution, hardware-facing backends, kernel primitives and bounded native interfaces. Its current product implementation is a C11 workstation and native core; this document does not claim a separate Pytyliki parser or compiler is shipped.
- **Ventu / VentuSample** — the audio/DSP domain and its bounded processing algorithms. The current VentuSample product is an offline C++20 workstation with a C11 DSP layer; it is not a kernel, driver, scheduler or general-purpose DAK runtime.

The language split is a separation of authority, not a naming exercise. Source ownership follows observable behavior and the trust boundary where that behavior is enforced.

## 2. Current evidence and target status

| Area | Verified repository baseline | Target or missing evidence |
|---|---|---|
| Reaper | .rpr frontend, Semantic Core v1, conformance corpus, bytecode VM and an experimental native path | Complete DAK systems type/effect checking, shared verified IR on every backend, production native backend and full parity |
| Pytyliki | Native C11 workstation, processor discovery, bounded measurements, memory/numerical primitives, C ABI and simulated hardware contracts | DAK privileged mechanism implementations, page tables, context switching, device drivers, syscall/IPC enforcement and target backend qualification |
| VentuSample | C++20 offline workstation, C11 DSP duties, bounded PCM16 workflow and deterministic offline routing | DAK audio-device service, callback-safe runtime, DMA/IRQ integration and a qualified real-time execution profile |
| DAK | x86-64 Stage 1 boot evidence, Boot Info validation, exception bootstrap, early frame allocation, QEMU BIOS/UEFI checks and Reaper policy contracts | Full memory manager, scheduler, processes, syscall ABI, drivers, filesystem, network stack, compositor and audio service |

A contract, catalog, fake backend, host application, generated preview or passing policy fixture is not proof of privileged kernel enforcement. Every status claim must link to the implementation and the test that establishes it.

## 3. Ownership matrix

| DAK subsystem | Reaper authority | Pytyliki authority | Ventu authority |
|---|---|---|---|
| Boot and target selection | Boot policy, target declarations, image manifest and transition invariants | Entry code, CPU setup, handoff decoding, target-specific bootstrap and image mechanisms | None |
| Physical and virtual memory | Mapping requests, quotas, address-space policy and denial rules | Frames, page tables, mappings, TLB operations, allocators and memory protection | None |
| Interrupts and timers | Priority, admission and lifecycle policy | Vector installation, controller access, timer source, ISR entry/exit and deferred work | None |
| Scheduler and processes | Task classes, resource limits, service policy and transition contracts | Context switching, run queues, preemption, process tables, syscall entry and reaping | None |
| IPC and services | Typed service descriptors, dependency graph, capability requests and restart policy | Handle tables, queues, shared-memory mapping, wait/wake and enforcement | None |
| Storage and networking | Mount, route, access and protocol policy | Block/network device mechanisms, bounded parsers, queues, DMA and kernel hooks | None |
| Graphics | Session/display policy, compositor intent and accessibility rules | Framebuffer/GPU device access, command submission, synchronization, presentation and input backends | None |
| Audio | Audio service policy, stream admission, format and latency budgets | Device discovery, DMA, IRQ, ring-buffer ownership and scheduling interface | DSP graph, resampling, generation, mixing and bounded audio processing |
| Build and release | Reaper compilation semantics, source manifests, reproducible build declarations and verification policy | Native target backend, object/section emission, ABI lowering, linking inputs and hardware-specific build operations | DSP artifact metadata and reproducible offline asset builds |

An implementation may call another owner only through a versioned interface. Reaper never becomes a substitute for a page-table implementation. Pytyliki never silently redefines Reaper source semantics. Ventu never acquires kernel privilege.

## 4. The system execution law

Every privileged or hardware-facing operation follows one explicit path:

```text
Reaper source
  -> parse against a versioned grammar
  -> resolve names, types, ownership and effects
  -> produce typed, source-mapped IR
  -> verify IR and capability requirements
  -> lower through the declared Pytyliki target backend
  -> enter a versioned DAK ABI
  -> revalidate the request in the native kernel boundary
  -> execute the bounded mechanism
  -> return a typed result and evidence record
```

The native boundary is authoritative. A successful Reaper check is necessary but never sufficient permission to touch a device, map memory, create a process or change CPU state.

For audio, the separate path is:

```text
Reaper audio policy
  -> validated ventu.dsp-graph/v1 plan
  -> DAK AudioSubsys admission
  -> Pytyliki device/ring-buffer mechanism
  -> bounded Ventu DSP kernel
  -> output buffer + timing/error evidence
```

Ventu processing does not call back into Reaper, perform syscalls from an audio callback or access hardware directly.

## 5. Cross-language invariants

1. **One semantic authority per behavior.** Reaper defines program meaning; Pytyliki defines native mechanism behavior; Ventu defines DSP operation behavior.
2. **No privilege by syntax.** A type, annotation, policy result or manifest entry cannot grant ring-0 execution.
3. **No raw cross-boundary pointers.** External interfaces use validated handles, bounded spans, explicit ownership and versioned layouts.
4. **No implicit resource acquisition.** Allocation, mapping, IRQ registration, DMA, process creation, filesystem and network effects are explicit.
5. **No implicit numeric conversions at system boundaries.** Width, signedness, unit, overflow and alignment are explicit.
6. **No unbounded kernel or callback work.** Loops, queues, memory, stack and execution budgets are statically or dynamically bounded.
7. **No semantic duplication.** Pytyliki and Ventu consume verified descriptors; neither implements a second Reaper parser.
8. **No production C17-throughput shortcut.** Reaper's experimental C17 AOT route is not a production DAK backend. DAK requires a verified native target path or a declared VM profile with measured limits.
9. **No false maturity.** `specified`, `partial` and `implemented` remain distinct, and each transition requires evidence.
10. **No hidden third runtime.** DAK-owned executable logic and tests follow the Reaper/Pytyliki ownership rule. Existing third-party boot/build tools are pinned build inputs, not DAK runtime subsystems.

## 6. Common request and result envelope

The following JSON is an illustrative interface shape, not an accepted DAK syscall or a shipped ABI:

```json
{
  "contract": "dak.native-request/v1",
  "operation": "memory.map",
  "target": "x86_64-dak",
  "abi": "DABI64/v1",
  "capability": "memory.map.user",
  "resource_budget": {
    "bytes": 16384,
    "deadline_ticks": 10000
  },
  "arguments": {
    "address_space": "handle:opaque",
    "virtual_range": {
      "start": "0x0000000040000000",
      "length": 16384
    },
    "permissions": ["read", "write"],
    "memory_kind": "anonymous"
  }
}
```

A native result must carry a stable status code, contract version, operation identity and optional evidence. It must not expose raw kernel pointers, unvalidated physical addresses or host-language object layouts.

Every interface version defines:
- field widths, signedness, alignment and byte order;
- ownership and lifetime of each input/output buffer;
- valid state transitions and failure atomicity;
- capability required for the operation;
- maximum input, output, allocation and time budgets;
- compatibility and unknown-field rules.

## 7. Reaper system-language requirements

The DAK profile must close these semantic gaps before privileged use:

- fixed-width integers and checked arithmetic, including explicit overflow behavior;
- distinct physical, virtual, user, kernel and device address types;
- pointers, references, slices and handles with provenance and lifetime rules;
- ownership/borrowing for mappings, locks, DMA buffers, IRQ registrations and process handles;
- typed results and errors; no ambient exception path in kernel code;
- function effects for allocation, I/O, MMIO, interrupts, DMA, scheduling, IPC, filesystem, network, graphics and audio;
- capability requirements that are checked at compile time where possible and rechecked by the kernel;
- explicit atomic ordering, critical sections and interrupt-safe operations;
- target profile, ABI, calling convention, linker sections, stack budget and panic policy;
- deterministic IR serialization, verifier rules and source-span mapping.

The existing .rpr Semantic Core v1 and implemented grammar remain frozen authorities. Proposed system syntax is not executable merely because a token is reserved. Each addition requires a versioned grammar/profile, machine-readable semantic contract, positive and negative fixtures, diagnostics and backend coverage.

## 8. Pytyliki native-system requirements

Pytyliki must provide independently testable native mechanisms with explicit platform adapters:

- CPU and firmware handoff validation;
- physical-frame allocator, page-table builder, virtual mapping and TLB coordination;
- per-CPU state, interrupt controller, timer and preemption primitives;
- process context, scheduler queues, syscalls and IPC;
- device discovery, resource ownership, MMIO mapping, IRQ and DMA lifecycle;
- block, network, graphics and audio device backends;
- compositor/input primitives and service transport;
- DABI64 entry/exit adapters, ABI layout tests and caller-buffer semantics;
- target build, object metadata, linker integration and reproducible artifacts.

The current C11 Pytyliki codebase is the native bootstrap implementation. Its workstation's read-only discovery and simulated hardware model must remain distinct from DAK's future privileged implementation. Physical MMIO, DMA, firmware writes and CPU control are not enabled by documentation alone.

## 9. Ventu audio requirements

Ventu's DAK role is limited to the audio domain. The current offline renderer is not a real-time engine. A future callback-safe profile must be separate from the existing offline workflow and must guarantee:

- preallocated buffers and state; no allocation, locks, file/network access or blocking calls in the callback;
- a typed acyclic graph, except explicit delayed-feedback edges with bounded state;
- fixed sample format, channel layout, sample rate, block size and maximum graph size;
- bounded per-node cost and a whole-block deadline budget;
- explicit latency, automation-event ordering, reset and failure semantics;
- finite-sample checks, denormal handling, clipping policy and deterministic scalar fallback;
- feature-gated SIMD selected only after Pytyliki reports OS-usable CPU state;
- xrun, underrun, overrun and deadline evidence without callback-side formatting or logging.

The DAK kernel/audio driver owns device and DMA access. Ventu receives only buffers and timing metadata granted by the AudioSubsys service.

## 10. Build and verification pipeline

The target build graph is:

1. Reaper source validation against the pinned semantic/profile versions.
2. Typed AST construction with complete binding IDs, effects and source spans.
3. HIR/MIR construction, ownership/effect analysis and verifier pass.
4. Target lowering for the pinned architecture and DABI64 version.
5. Pytyliki backend emission of native sections and relocation metadata.
6. Link against the versioned DAK native interface and pinned boot inputs.
7. Verify image layout, symbols, ABI manifests, checksums and provenance.
8. Run host tests, Reaper conformance, native unit tests and QEMU BIOS/UEFI smoke tests.
9. Record the exact source commits, compiler version, target profile and test evidence.

A build is rejected when a requested effect lacks a declared capability, a type/layout is unresolved, an IR verifier fails, a backend claims unsupported features or the artifact does not match its manifest.

## 11. Dependency-ordered implementation gates

| Gate | Deliverable | Required proof |
|---|---|---|
| L0 — language contracts | Versioned profiles, types, effects, ABI layouts and schemas | Schema checks, normative fixture set, source ownership audit |
| L1 — boot and memory | Entry, handoff, frame allocation, page tables and mapping primitives | QEMU BIOS + UEFI, bounds/permission tests, fault-path tests |
| L2 — interrupts and time | GDT/TSS/IDT lifecycle, controller, timers, per-CPU state | Descriptor/IST tests, injected interrupt tests, bounded latency measurements |
| L3 — scheduling and processes | Context switch, run queues, process states and syscall entry | Deterministic scheduler tests, isolation tests, syscall fuzz/bounds tests |
| L4 — services and devices | IPC, service lifecycle, storage/network and driver contracts | Capability-denial tests, fake-device tests, hardware qualification per backend |
| L5 — graphics and audio | Presentation path, device DMA, AudioSubsys and DSP integration | Frame correctness, xrun/deadline tests, device-specific validation |
| L6 — release and self-hosting | Native compiler path, reproducible images and release evidence | Clean rebuild, artifact provenance, QEMU matrix, conformance parity |

Gates are sequential where a later layer depends on an earlier privilege or lifecycle guarantee. A policy fixture cannot bypass a missing native gate.

## 12. Change protocol

A cross-repository semantic change updates the owner first, then its adapters and consumers:

1. Reaper language/profile contract and conformance fixtures.
2. Pytyliki ABI/mechanism contract and native implementation tests.
3. Ventu DSP contract only when the audio domain is affected.
4. DAK integration map, source pins, release manifest and QEMU/host tests.
5. Migration notes and implementation ledger.

Each pull request must identify the contract version, supported subset, unsupported constructs, changed ABI fields, test evidence and rollback path. No pull request may mark a subsystem implemented based only on a new specification.

## 13. Non-goals

This architecture does not declare a complete DAK OS, a Pytyliki source compiler, a Ventu kernel language, a real-time audio engine, an Elbrus backend, a complete GPU driver or a production-ready native Reaper compiler. Those are separate engineering outcomes with explicit proof obligations.

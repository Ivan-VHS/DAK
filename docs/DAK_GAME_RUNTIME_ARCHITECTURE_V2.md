# DAK Game Runtime Architecture v2

**Status:** normative target architecture; implementation is staged and not implied by this document.  
**Product:** DAK.  
**Subsystem:** DAK Game Runtime.  
**Primary architecture:** x86-64 Intel/AMD.  
**Policy language:** Reaper (.rpr).  
**Native systems language/toolchain:** Pytyliki (.ptl).  
**Cross-layer authority:** versioned DAK contracts and native capability checks.

## 1. Purpose and product identity

DAK Game Runtime makes games a first-class operating-system workload. It coordinates the complete execution path from trusted process identity and input acquisition through CPU scheduling, memory residency, storage streaming, graphics submission, presentation, audio, networking and power management.

The optimization target is predictable end-to-end behavior under sustained load—not a headline average-FPS number. DAK measures frame-time distributions, scheduling interference, input-to-present delay, missed presentation deadlines, resource pressure and recovery behavior.

This architecture adopts the useful engineering intent of the supplied gaming-platform concept, but it does not create a second operating-system identity. DAK remains the operating system. NEXUS is not a DAK product name, kernel, runtime or ABI namespace. New components and contracts use DAK terminology.

The following claims are explicitly rejected as architectural requirements:

- "Zero overhead" as a literal guarantee. Every kernel, driver, scheduler, translation layer and compositor has measurable cost.
- Giving a game 99% of CPU time or starving all other work. Kernel safety, input, audio, display, system interaction and fault recovery must remain serviceable.
- Predicting a mouse movement before its hardware event exists. The system can reduce wake-up and dispatch delay; it cannot know future physical input.
- Unconditional "direct frame access". Presentation depends on the display path, window system, driver and hardware capabilities.
- A universal claim that DirectX games run faster than on Windows. Translation introduces cost and behavior differences; performance must be measured per title and device.
- A hidden Windows VM as an anti-cheat solution. Virtualization does not create vendor trust or guarantee anti-cheat compatibility.
- Guaranteed zero-copy storage-to-VRAM transfer. DMA, IOMMU, page pinning, staging, cache coherency and GPU memory topology determine the viable path.

## 2. Architectural laws

1. **Evidence precedes capability claims.** A contract, catalogue, policy, mock provider or host application is not native OS enforcement.
2. **Kernel mechanisms stay generic.** The kernel exposes bounded scheduling, memory, process, interrupt, I/O and device primitives. Game-specific behavior belongs in policy and user-space services.
3. **Reaper decides; Pytyliki enforces.** Reaper validates intent and selects policy. Pytyliki independently authenticates the caller, validates capabilities and bounds, executes the authorized native mechanism and returns the actual result.
4. **Contracts own cross-layer meaning.** No repository imports another repository's private runtime internals. Cross-repository communication uses versioned DAK records and explicit ABIs.
5. **User-space first for complex drivers.** Display, GPU, audio, network and peripheral stacks use restartable user-space services wherever the hardware ABI permits. Only the narrow privileged mechanism remains in the kernel.
6. **No priority class can suppress kernel correctness.** Fault handling, interrupt completion, memory safety, watchdogs and device recovery are never sacrificed to improve a game benchmark.
7. **No unbounded reservation.** CPU time, memory, DMA mappings, queue depth, file requests, telemetry history and replay buffers have explicit limits.
8. **Every system-changing profile is transactional.** A change requires explicit consent, a valid pre-change snapshot, capability authorization, bounded parameters and a verified restore result.
9. **Unknown is not zero.** Missing sensors, unsupported devices and unverified runtime behavior remain unknown or unsupported; they are never synthesized as successful measurements.
10. **Compatibility is isolated.** Windows semantics, prefixes, registry views, translation runtimes and anti-cheat integrations are isolated per application and versioned independently.

## 3. Ownership and dependency direction

| Layer | Canonical owner | Owns | Must not own |
|---|---|---|---|
| Product architecture | DAK | System identity, component map, version policy, evidence and release gates | Runtime-private implementation details |
| Contracts | DAK schemas and ABI specifications | Wire records, stable errors, capability names, version negotiation | Hardware execution |
| Policy and orchestration | Reaper | Session state, workload classes, admission decisions, profiles, launch plans, service orchestration | MMIO, DMA, page tables, interrupt programming, context switches |
| Native mechanisms | Pytyliki | CPU topology, scheduling, memory, process primitives, timers, interrupts, DMA/IOMMU, device brokers and native enforcement | Product policy, launcher UX, store metadata |
| Device services | Pytyliki native components and qualified providers | GPU, HID, audio, storage and network device access behind explicit interfaces | Unbounded kernel access from applications |
| User-space runtime | Reaper services with Pytyliki native backends | Game launch, compatibility, pipeline cache, audio graph, input routing, asset streaming and capture orchestration | Direct privileged access |
| User experience | Mora | Library, session controls, overlays, profiles, workspace transition and diagnostics | Kernel authority or direct device mutation |
| Peer workbenches | OPlague, VentuSample, Pytyliki workstation | Optional device evidence, audio tooling and diagnostics through versioned adapters | Implicit kernel capability |
| Verification | DAK CI and evidence | Conformance, native tests, QEMU boots, hardware traces and compatibility matrix | Claiming a capability from a mock or policy-only test |

Required call direction:

~~~text
Mora / application
    -> Reaper game service
        -> versioned DAK request contract
            -> Pytyliki capability gate
                -> native kernel or device mechanism
            <- bounded native result + evidence
        <- Reaper policy result
    <- UI state and user-visible diagnostics
~~~

Forbidden dependencies:

- Reaper policy -> privileged hardware implementation.
- Kernel -> Reaper runtime, desktop UI, hosted runtime or game launcher.
- Game process -> raw MMIO, unrestricted DMA or arbitrary device memory.
- Mora/browser content -> shell command, arbitrary executable path or unauthenticated localhost control endpoint.
- Peer repository -> another repository's private implementation path.

## 4. Runtime model

### 4.1 Game installation and identity

The Game Library is an inventory and launch coordinator, not a competing store and not a DRM bypass. It can index user-authorized locations and installed launchers, preserve source ownership, and present a unified catalogue.

Each entry contains:

- stable DAK game identity;
- source and launcher identity;
- executable and package inventory references;
- architecture and runtime requirements;
- compatibility profile and pinned runtime version;
- graphics, audio, input and anti-cheat declarations;
- content roots and user-data roots;
- provenance and validation state.

A filename match is only a discovery hint. It is not proof of identity, ownership, foreground status or authorization.

### 4.2 Session lifecycle

Canonical session states:

~~~text
idle
  -> admitting
  -> starting
  -> foreground
  <-> background
  -> restoring
  -> idle

admitting / starting / foreground / background / restoring
  -> failed
failed
  -> restoring
  -> idle
~~~

A session is active only after the native process manager confirms the root process handle, generation and process ancestry. A session is not idle until process ownership is released and every temporary profile change is restored or reported as unresolved.

A session request is user intent. It is not proof that a game started. The native process manager returns the created process handle and a generation-bound identity record. The service then binds child processes through authenticated parent/child relationships and explicit launcher handoffs.

### 4.3 Trusted process identity

Use opaque, generation-bound process and thread handles in security decisions. Numeric PIDs may appear in diagnostics, but they are reusable identifiers and must not be the authority for resource grants.

The trusted process record contains:

- opaque process handle and generation;
- parent process handle;
- executable object identity and content digest where available;
- signer/provenance result as a separate fact;
- owning user and capability set;
- session membership established by the native process manager;
- foreground ownership established by the window/session service.

A basename, command line, user-provided PID, window title or game catalogue entry cannot independently authorize scheduling, memory reservation, GPU access or anti-cheat privileges.

### 4.4 Workload description

A workload record distinguishes:

- process identity;
- thread identity;
- work class;
- priority band;
- relative or absolute deadline;
- execution budget and replenishment period;
- CPU placement hint;
- resource lease references;
- lifecycle state and cancellation generation.

The kernel validates all fields again. A Reaper-approved workload is not automatically admitted to the native run queue.

## 5. CPU scheduling and latency control

### 5.1 Scheduler design

Use one generic preemptive, SMP-capable scheduler with workload contracts. Do not create a separate game-only scheduler or allow the game session to bypass normal kernel safety.

Initial work classes:

| Class | Examples | Policy |
|---|---|---|
| kernel-critical | exception handling, interrupt completion, memory safety, watchdog | Never suppressed by a game session |
| input-audio-present | HID dispatch, audio callback, display/presentation completion | Bounded latency target; reserved service capacity |
| foreground-game | simulation, render submission, streaming decode, game workers | Deadline-aware admission and measured budget |
| interactive-system | shell input, accessibility, session and security UI | Remains responsive during gameplay |
| background | ordinary user applications and non-urgent transfers | Capped and deferred only within declared limits |
| maintenance | indexing, package maintenance, update preparation | Deferable; never run unbounded work during a foreground session |

The scheduler uses deadline-aware selection inside admitted capacity, with starvation prevention and explicit budget replenishment. The design combines priority, deadline, execution budget, wait time, CPU capacity and thermal constraints. A high priority value alone cannot create additional processor capacity.

A foreground session may receive a reserved share and lower interference from optional background work. It must not receive a hard promise that every frame will meet its deadline on arbitrary hardware. Admission control rejects or degrades reservations that exceed measured capacity.

### 5.2 Hybrid CPU topology

The topology provider reports logical processors, core relationships, capacity class, cache topology, NUMA relationships, online state and supported scheduling hints.

Placement policy:

- detect capabilities from validated firmware and processor data;
- prefer higher-capacity cores for latency-sensitive game work only when measurements support the choice;
- retain efficient cores for suitable background tasks;
- adapt to thermal pressure, power mode, core availability and observed frame phase;
- do not hard-code "P-core" and "E-core" assumptions into generic scheduler contracts;
- allow user overrides through reversible profiles, but keep the kernel's safety and capability checks authoritative.

### 5.3 Frame-aware budget model

The display refresh interval provides a target frame interval, not a CPU execution guarantee.

For fixed refresh:

~~~text
frame_interval_us = floor(1_000_000 / refresh_rate_hz)
~~~

For variable refresh, the runtime uses the active display timing range and measured presentation feedback. The scheduler accepts application phase hints—input, simulation, render submission, background streaming—but does not assume that every game follows the same thread model.

Track at minimum:

- runnable and blocked duration by thread;
- run-queue wait and context-switch delay;
- deadline misses and budget overruns;
- CPU capacity and thermal throttling;
- interrupt and deferred-work interference;
- frame-time distribution and missed-present count.

Priority inheritance or an equivalent bounded mechanism is required for locks used by time-sensitive threads. No game profile may disable watchdogs, interrupt handling or required kernel work.

## 6. Memory, GPU residency and asset streaming

### 6.1 System memory

Required native primitives:

- physical frame allocation and release;
- virtual address-space creation and teardown;
- page-table mapping with permission checks;
- demand paging and fault handling;
- bounded working-set accounting;
- memory pressure notification and reclaim;
- pinned-page leases with owner and expiry;
- DMA-safe mapping and IOMMU enforcement.

The game policy may request a working-set target. The memory manager decides whether it is admissible. It must not blindly swap out all non-game memory or evict any page solely because its process is not the foreground game.

### 6.2 GPU memory

The graphics runtime reports device heaps, budgets, committed use, residency, queue ownership and eviction events through the driver/provider contract. The OS must distinguish dedicated VRAM from shared system memory.

GPU resources are referenced through opaque handles and bounded leases. A lease carries owner, device generation, memory range, access mode, mapping state and release conditions. The native backend verifies DMA/IOMMU mapping, page pinning, cache coherency and device ownership before submission.

"Predictive VRAM" becomes **GPU residency management**:

- use application-provided asset hints where available;
- use observed access and eviction telemetry where reliable;
- prefetch only within an explicit memory budget;
- prioritize near-term resources without evicting pinned or protected resources;
- treat predictions as advisory and fall back on demand loading.

### 6.3 Asynchronous asset pipeline

Canonical pipeline:

~~~text
game request
 -> storage request queue
 -> filesystem and block-device service
 -> bounded host-memory staging lease
 -> decompression / transformation queue
 -> GPU upload or shared-memory destination
 -> fence completion
 -> resource-ready event
~~~

The pipeline supports asynchronous reads, batched requests, bounded completion queues, request cancellation, per-session I/O budgets and backpressure.

Zero-copy is an optimization, not an invariant. It is allowed only when buffer alignment, page pinning, device addressability, IOMMU mapping and cache-coherency conditions are satisfied. Otherwise, use the smallest safe number of staging transitions.

GPU decompression is optional and capability-gated. The runtime must retain a CPU decompression fallback and verify the resulting content. Queue capacity and staging-buffer size are declared limits; full queues produce backpressure rather than hidden unbounded allocation.

## 7. Graphics and presentation

### 7.1 Native graphics path

Vulkan is the primary native graphics API. DAK must provide a loader/runtime boundary, device enumeration, qualified driver interfaces, memory/queue synchronization and a supported presentation surface.

The kernel does not implement a high-level Vulkan API. It provides only the required device, memory, synchronization, interrupt and isolation mechanisms. User-mode graphics drivers own command validation and API translation wherever their design permits.

### 7.2 Presentation model

The presentation path supports:

- swapchain acquisition and presentation;
- explicit fences/semaphores and queue ownership;
- fullscreen and borderless presentation;
- multi-monitor routing;
- refresh-rate and VRR mode negotiation;
- HDR metadata and color-space negotiation when supported;
- frame pacing and presentation feedback;
- safe fallback to compositor presentation.

**Direct scanout** is a compositor optimization, not a game API promise. It is eligible only when the surface, format, scaling, overlays, display plane and driver constraints permit it. If an overlay, capture, accessibility surface, multi-window composition or unsupported mode is active, the compositor may need to compose normally.

The compositor must never claim that a frame reached the physical display merely because a present request was queued.

### 7.3 Shader and pipeline cache

Use the name **pipeline cache**, not a generic "shader booster".

The cache key includes:

- game and content identity;
- shader or pipeline content digest;
- graphics API and translation backend version;
- physical-device identity and pipeline-cache UUID where exposed;
- driver version and compiler version;
- relevant specialization constants and feature set.

Cache writes are atomic, bounded by quota and safe against truncated/corrupt entries. Cache data is untrusted input: validate structure and compatibility before reuse. A cache hit means the artifact was found and accepted; it does not prove that all runtime compilation stutter has disappeared.

### 7.4 Overlay and capture

The overlay is a separate user-space graphics client with an explicit presentation integration contract. It must not rely on arbitrary DLL injection or bypass a game's protected process boundary.

If direct scanout is active, an overlay may require a controlled transition back to composition. The UI reports when an overlay, capture session or performance HUD changes the presentation path.

## 8. Windows compatibility

### 8.1 Compatibility strategy

DAK does not attempt to reimplement the entire Windows kernel before launching its first compatible game. The compatibility runtime is modular and isolated per application.

The staged strategy is:

1. Native DAK process, memory, syscall, filesystem, input, audio and graphics contracts.
2. PE32/PE32+ validation, image mapping and an explicit Windows ABI boundary.
3. A qualified Win32/NT compatibility runtime with per-game prefixes and version pinning.
4. Graphics translation backends: evaluate and integrate maintained upstream projects, including separate Direct3D 8/9/10/11 and Direct3D 12 translation paths, with license and provenance records.
5. Per-title conformance and compatibility evidence before promoting a runtime version.

Do not design a single homemade JIT as the entire Windows compatibility layer. Instruction translation, NT object semantics, Win32 APIs, registry behavior, TLS, exceptions, COM, media, launchers and DRM are independent compatibility domains.

### 8.2 Runtime isolation

Every compatibility prefix has a bounded virtual filesystem view, registry view, environment, runtime versions, logs, shader cache and snapshot metadata. A game cannot silently share mutable state with another prefix.

The launcher accepts typed executable and argument records. It does not pass arbitrary user-controlled strings to a shell. Prefix creation and launch planning are separate from execution and must report explicit readiness states.

### 8.3 Anti-cheat

Anti-cheat support is a title-by-title publisher integration and qualification programme.

- No anti-cheat bypass, spoofed platform identity or hidden kernel inspection.
- No promise that a Windows kernel driver can be safely loaded into DAK.
- No assumption that a VM with GPU passthrough is indistinguishable from bare metal.
- Prefer vendor-supported user-space or compatibility-runtime integration.
- Kernel-level anti-cheat support requires a vendor-approved interface, reviewed threat model, signed and isolated native component, explicit user consent and repeatable compatibility evidence.
- Unsupported anti-cheat titles must be visibly marked unsupported.

Proton's own publisher guidance demonstrates that support for common anti-cheat middleware requires per-title developer configuration; the operating system cannot unilaterally enable it. See the references at the end of this document.

## 9. Input, audio and network

### 9.1 Input

The input path is a timestamped event pipeline:

~~~text
HID device
 -> native bus and HID driver
 -> bounded kernel event ring
 -> input service
 -> focus and session routing
 -> application input queue
~~~

Support hotplug, device identity, capability discovery, duplicate-interface grouping and disconnect recovery. Expose stable device handles rather than relying on device names. Raw Input, DirectInput and XInput compatibility adapters belong in the Windows runtime, not the kernel.

Input timestamps must record clock domain and measurement point. High polling rates are supported only when the device, bus and driver can sustain them without starving other work.

### 9.2 Audio

The audio stack uses a bounded low-latency user-space graph backed by native device services. It supports device discovery, format negotiation, period sizing, stream priority, clock synchronization and hot device switching.

The audio callback must avoid blocking allocation, filesystem access and unbounded locks. A game may request an exclusive stream only through a declared capability and with an explicit fallback. Shared audio remains available for system sounds and accessibility.

HRTF is a software or provider-backed spatialization feature. Do not claim that every sound card contains an accessible DSP or that all spatialization is performed outside the CPU.

### 9.3 Network

Use flow ownership and socket identity—not port numbers or guessed packet signatures—as the primary policy input.

The stack provides bounded queues, per-flow classification, congestion-aware scheduling, receive/transmit timestamping, loss and jitter counters, and explicit game-session QoS requests. Bulk transfers can be throttled during gameplay within a user-defined policy.

The system cannot reserve an ISP route or guarantee a router's behavior without cooperation from that equipment. DSCP marking or router integration is optional and must be advertised as negotiated support. Do not disable Nagle or other TCP behavior globally; protocol and application semantics decide whether batching is appropriate.

## 10. Power, thermal and device recovery

A game profile is a declarative request, not a set of arbitrary register writes.

Permitted policy dimensions may include CPU budget, placement hints, background I/O cap, cache quota, display mode request, audio period request and capture budget. Device clocks, fan curves, voltage and firmware controls remain unavailable unless a qualified provider exposes a narrow interface and the user explicitly authorizes it.

Each profile transaction has:

1. request validation;
2. user consent;
3. capability check;
4. pre-change snapshot;
5. bounded apply operation;
6. provider result and evidence;
7. rollback or explicit unresolved state.

Thermal and electrical safety outrank game performance. A thermal emergency may reduce the game's budget and must be surfaced as a reason, not hidden as unexplained FPS loss.

A user-space driver crash may permit a service restart. A GPU reset, lost device or DMA isolation failure may still terminate the game. Recovery behavior must be defined per device and operation; "driver restart without game interruption" is not a universal guarantee.

## 11. Security and trust

Required security foundations:

- verified boot chain and signed system image policy;
- kernel-enforced address-space and capability isolation;
- per-process handles and resource ownership;
- IOMMU-backed DMA isolation where hardware supports it;
- signed and provenance-tracked driver packages;
- strict user-space service boundaries;
- replay-resistant local service requests;
- user consent for device-affecting actions;
- local-first performance telemetry with explicit export consent;
- audit records for profile application, driver load, compatibility execution and rollback.

A game does not receive kernel privilege because it is popular, signed or protected by an anti-cheat product. Anti-cheat vendors receive only documented, narrow integration points. Security controls, watchdogs, thermal limits, accessibility and recovery paths cannot be disabled by a game profile.

## 12. Mora user experience

Mora exposes two session surfaces without treating them as two operating systems:

- **Game surface:** library, launch state, controller navigation, session controls, performance HUD, capture state, audio/input selection and recovery notices.
- **Workspace surface:** normal DAK desktop applications, file access, modding tools, browser, streaming tools, diagnostics and developer workflows.

Changing surfaces does not terminate the game process. The window/session service changes focus and presentation policy while preserving process identity and resource ownership. Background applications remain constrained by their declared budgets rather than being indiscriminately killed.

The Game Library aggregates user-authorized installations and launcher entries. It does not replace third-party stores or bypass their sign-in, DRM, ownership checks or update mechanisms.

## 13. Performance evidence and acceptance metrics

Every published performance result must include the game build, runtime build, device identifiers, driver versions, display mode, power/thermal state, test scene, sample duration, provider identity and measurement validity.

Required metrics:

| Domain | Measurements |
|---|---|
| Frame pacing | frame-time p50, p95, p99 and p99.9; 1% and 0.1% low only with adequate sample size; missed presents |
| CPU | run-queue wait, per-thread execution, context switches, interrupt/deferred-work time, throttling |
| Input | device sample, kernel receive, dispatch and application-consume timestamps |
| Graphics | CPU submit, GPU start/end, queue depth, present enqueue and present feedback |
| Memory | working set, page faults, reclaim, VRAM budget/use, residency and eviction |
| Storage | request latency, queue depth, bytes/s, decompression time and backpressure |
| Audio | callback duration, underruns, period, clock drift and device-switch time |
| Network | RTT distribution, jitter, loss, retransmits and queue delay |
| Stability | crashes, device resets, memory growth and recovery/rollback outcome |

Input-to-present latency is not the same as input-to-photon latency. A physical display measurement requires a calibrated external instrument or a validated hardware measurement path. Software timestamps alone must not be labeled as photon measurements.

A performance comparison against Windows must use the same machine, firmware, game build, scene, display settings, driver release, runtime settings and thermal/power conditions. Report distributions and uncertainty; do not publish an unqualified FPS uplift.

## 14. Target source layout and naming

The target layout follows the repository division used by Reaper and Pytyliki: domain policy in Reaper, privileged mechanisms in Pytyliki, public contracts in DAK, and user-facing orchestration in Mora.

~~~text
contracts/
  game/
    session.v1.schema.json
    process_identity.v1.schema.json
    workload.v1.schema.json
    resource_lease.v1.schema.json
    device_capability.v1.schema.json
    frame_trace.v1.schema.json
    compatibility_profile.v1.schema.json

system/
  game/
    session_policy.rpr
    workload_policy.rpr
    profile_policy.rpr
    compatibility_policy.rpr
    capture_policy.rpr
  services/
    game_session.rpr
    game_library.rpr
    game_launch.rpr

kernel/
  process/
    process_identity.ptl
    process_lifecycle.ptl
    syscall_dispatch.ptl
  scheduling/
    task_scheduler.ptl
    deadline_admission.ptl
    processor_placement.ptl
    timer_dispatch.ptl
  memory/
    address_space.ptl
    working_set.ptl
    dma_buffer_lease.ptl
  interrupts/
    interrupt_router.ptl
    clockevent_dispatch.ptl
  devices/
    device_registry.ptl
    iommu_mapping.ptl
    device_broker.ptl

drivers/
  user/
    gpu/
    hid/
    audio/
    storage/
    network/

services/
  graphics/
    vulkan_runtime.rpr
    display_compositor.rpr
    presentation_service.rpr
  audio/
    audio_graph.rpr
  input/
    input_router.rpr
  storage/
    asset_stream.rpr
  network/
    flow_qos.rpr
  compatibility/
    windows/
      process_abi.rpr
      api_surface.rpr
      prefix_store.rpr
  game/
    pipeline_cache.rpr
    performance_trace.rpr
    replay_capture.rpr

applications/
  mora/
~~~

This is a target map, not a command to create empty files. A module is added only when it owns a real responsibility, has a versioned interface, has tests and has an implementation/evidence status.

### 14.1 Canonical naming decisions

| Existing or proposed term | A — Minimalist | B — Infernal | C — Domain | Canonical decision |
|---|---|---|---|---|
| NEXUS gaming OS | DAK Game Runtime | DAK Execution Forge | Game Workload Platform | **DAK Game Runtime** — DAK remains the product and OS |
| Hyper-Game Mode | foreground game session | session adjudication | foreground workload mode | **foreground game session** |
| Priority Starvation | budget scheduling | deadline adjudication | deadline-aware SMP scheduling | **deadline-aware scheduling** |
| Predictive VRAM Streaming | GPU residency | residency vault | GPU memory residency management | **GPU memory residency** |
| Direct Frame Access | direct scanout | frame seal | direct-scanout presentation path | **direct-scanout path** |
| DX-Native | Windows graphics translation | compatibility forge | Direct3D-to-Vulkan translation | **Windows graphics translation** |
| Nexus-QoS | flow QoS | flow adjudication | per-flow network scheduling | **per-flow QoS** |
| Universal Game Hub | game library | library registry | launcher aggregation service | **Game Library** |
| duckos/gaming/session.rpr | system/game/session_policy.rpr | system/game/session_pact.rpr | system/game/session_contract.rpr | **system/game/session_policy.rpr**, after migration parity |
| duckos/kernel/processor.rpr | split CPU modules | processor forge | topology and placement policy | **cpu_topology + processor_placement**, after ownership split |
| duckos/gaming/policy.py | compatibility adapter | policy bridge | legacy host adapter | **retain as compatibility source until Reaper parity** |

Infernal vocabulary is used only when the real operation establishes the corresponding guarantee. Do not use "verify", "seal", "attest", "reserve", "isolate" or "rollback" as labels for a request that has not completed that operation.

### 14.2 Identifier rules

- Reaper functions use domain verbs: **validate_game_session_request**, **classify_game_workload**, **admit_resource_profile**, **compute_frame_deadline_us**, **build_compatibility_launch_plan**.
- Pytyliki operations name the native mechanism: **enumerate_cpu_topology**, **admit_task_budget**, **map_dma_buffer**, **submit_device_queue**, **read_monotonic_counter**.
- Booleans distinguish facts (**is_foreground**), permissions (**allow_capture**) and requests (**request_exclusive_audio**).
- Time and size names carry units: **_ns**, **_us**, **_bytes**, **_pages**, **_hz**.
- Cross-repository contract names use the DAK prefix, for example **dak.game.session.v1**, **dak.game.workload.v1**, **dak.game.resource_lease.v1**, **dak.game.frame_trace.v1** and **dak.game.compatibility_profile.v1**.
- Public ABI fields are not renamed without a version increment and a migration/compatibility plan.
- Existing **duckos/** paths and serialized names remain unchanged until a reviewed parity migration updates all callers, tests, registries and pinned consumers.

## 15. Migration from the current repository

The current source of truth is deliberately mixed maturity:

| Existing source | Current meaning | Migration rule |
|---|---|---|
| duckos/gaming/session.rpr | Reaper reference policy for session lifecycle and task admission | Preserve behavior; split only where contracts and tests prove ownership |
| duckos/kernel/scheduler.rpr, processor.rpr, deadline_admission.rpr, timing.rpr | Reaper scheduling/topology/deadline policies | Keep policy-only; implement mechanisms in Pytyliki |
| kernel/, foundation/ C/Assembly | Existing Stage 1 bootstrap and host-tested primitives | Compatibility/bootstrap only; replace after Pytyliki parity and boot evidence |
| duckos/gaming/*.py and other Python tools | Existing host compatibility and read-only tooling | No new canonical product logic; retain until Reaper/Pytyliki replacement passes parity |
| mora/native/main.cpp | Host-native Qt application | Host surface only; not the kernel compositor or DAK user session |
| Windows PE inspection and prefix scaffold | Read-only compatibility foundation | Do not claim executable loading or game launch until native process/ABI/services exist |
| catalogs/game-performance-rules.v1.json and packaged copy | Canonical 66-rule source and parity copy | Preserve identifiers and byte parity; bind rules to new contracts without duplicating the catalogue |

Never perform a mass rename as the first migration step. For each candidate, inspect imports, callers, build targets, schemas, serialized files, documentation and submodule consumers; record A/B/C options; add aliases only where compatibility is needed; test old/new parity; migrate references; then remove the old name in a separate reviewed change.

## 16. Delivery sequence

### Gate 0 — Contract and naming baseline

- Add the target architecture and machine-readable component registry.
- Define session, process identity, workload, resource lease and evidence schemas.
- Keep the existing 66-rule catalogue canonical.
- Add negative tests for untrusted identities, invalid capabilities, malformed versions and unknown providers.

### Gate 1 — Executable kernel foundation

Before a gaming scheduler can be considered functional, deliver and verify: address spaces, process/thread lifecycle, syscall ABI, timer/clockevent handling, external interrupt routing, SMP startup, preemptive context switching, synchronization and kernel-enforced capabilities.

Current Stage 1 boot evidence does not satisfy this gate.

### Gate 2 — Generic resource mechanisms

Deliver reusable CPU budget admission, topology-aware placement, memory reclaim, I/O completion queues, device ownership, IOMMU/DMA leases and monotonic tracing. Prove them without a game-specific code path.

### Gate 3 — Interactive device path

Deliver HID hotplug and timestamped dispatch, bounded audio streams, network socket ownership/QoS, storage queueing and recoverable user-space driver supervision.

### Gate 4 — Graphics runtime

Qualify GPU enumeration and memory budgets, user-mode driver interface, Vulkan loader/ICD, queue synchronization, compositor, presentation feedback, display mode changes and device-loss recovery.

### Gate 5 — Game session and library

Connect trusted process identity to Reaper session policy, then implement Mora launch/session surfaces, transactional profiles, per-game runtime pinning, pipeline cache and performance traces.

### Gate 6 — Windows compatibility

Integrate qualified compatibility and translation backends with provenance, license review, per-title test results and version rollback. Do not promise broad game coverage from PE parsing alone.

### Gate 7 — Capture, certification and release

Add bounded replay capture, supported overlays, hardware qualification matrix, anti-cheat publisher integrations, atomic system updates and recovery qualification.

A later gate cannot be marked complete because an earlier gate has a design document or passing reference-policy tests.

## 17. Verification and release gates

Every subsystem must have:

- a versioned contract and schema validation;
- positive, negative, boundary, malformed-input and resource-exhaustion tests;
- Reaper conformance tests on the tree-walk/reference and VM engines;
- Pytyliki native tests with explicit fake and real hardware boundaries;
- architecture-specific build and QEMU integration evidence where applicable;
- ABI compatibility and caller-identity tests;
- leak, queue saturation, cancellation and device-loss tests;
- reproducible real-device traces before any latency/performance claim;
- explicit maturity labels: **implemented**, **partial**, **planned**, **unsupported**, **not_assessed**.

The acceptance criterion is not "the game launches once". It is repeatable session creation, bounded resource use, correct teardown, safe failure, measurable performance and honest compatibility reporting across the declared hardware matrix.

## 18. Current implementation boundary

This document remains the normative target architecture; a partial native user-space Game Engine Core has since been added in src/game_engine.c and include/dak/game/engine.h. That slice provides bounded entity/component state, fixed-point fixed-step simulation, input/event queues and render/audio intents. It is not a kernel game runtime and does not add GPU drivers, Vulkan queue/presentation, collision physics, an audio DSP/device engine, network QoS, process/session manager, Windows execution runtime, anti-cheat integration, shader compiler, replay capture or A/B updater.

The repository's current Stage 1 kernel evidence remains the authority for boot status. Reaper gaming-session policy remains reference-policy execution until a native Pytyliki backend consumes and independently enforces its contracts. The host-native Mora application remains a host application until DAK can create and manage a real user session. See DAK_GAME_ENGINE_CORE_V1.md for the new partial implementation and its explicit limits.

## References

- [DAK Gaming System Architecture v1](DAK_GAMING_SYSTEM_ARCHITECTURE_V1.md)
- [DAK implementation status](IMPLEMENTATION_STATUS.md)
- [DAK Windows compatibility boundary](WINDOWS_COMPATIBILITY.md)
- [DAK Infernal naming standard](INFERNAL_NAMING_STANDARD.md)
- [Reaper](https://github.com/Ivan-VHS/Reaper) — semantic contracts and .rpr policy.
- [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) — native systems mechanisms and .ptl direction.
- [Vulkan specification: execution model and queues](https://registry.khronos.org/vulkan/specs/latest/html/vkspec.html)
- [Vulkan presentation and swapchains](https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html)
- [Microsoft DirectStorage developer guidance](https://github.com/microsoft/DirectStorage/blob/main/Docs/DeveloperGuidance.md)
- [Steamworks Proton anti-cheat guidance](https://partner.steamgames.com/doc/steamhardware/proton)

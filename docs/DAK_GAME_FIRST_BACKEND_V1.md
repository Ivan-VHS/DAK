# DAK Game-First Backend Architecture v1

**Status:** normative target architecture. New Reaper policies and schema fixtures are submitted for contract validation; privileged mechanisms remain unimplemented until Pytyliki provides native evidence.  
**Product:** DAK.  
**Primary target:** x86-64 Intel/AMD, including hybrid P-core/E-core systems. Elbrus is a separately qualified secondary target.  
**Objective:** minimize and stabilize input-to-frame latency without weakening correctness, isolation, user consent or thermal safety.

## 1. Product law and truthful capability boundary

DAK is a game-first operating system, not a Windows-compatible office desktop with a game-mode toggle. The system gives the game a short, explicit path through input, scheduling, memory, graphics, audio and presentation. Optional background work is deferred before critical work is displaced.

Zero-overhead is an engineering objective, not a physically achievable promise. Context switches, memory mappings, command validation, display scan-out, synchronization, DMA setup and security boundaries all have real costs. Every claimed improvement is measured against a reproducible baseline. Average FPS alone is insufficient; p50/p95/p99 frametime, 1%/0.1% lows, input-to-submit latency, measured input-to-photon latency, underruns and reset counts are required.

The current Stage 1 image is a boot, exception and early-memory milestone. This architecture does not claim that DAK already has a complete preemptive multicore scheduler, native P/E pinning, APIC clockevent scheduling, GPU driver, Vulkan submission backend, DX12 compatibility translator, HRTF DSP, kernel-bypass audio DMA, VWE, anti-cheat certification, scan-out overlay or A/B update enforcement.

The established source directory named duckos/ is retained as a legacy path during migration. It is not the product identity. New external contract IDs, documentation and interfaces are DAK-scoped. No mass path rename is part of this increment.

## 2. Ownership and dependency direction

| Domain | Canonical authority | Owns | Explicitly does not own |
|---|---|---|---|
| Game and OS policy | Reaper | Session state, task classes, admission, budgets, compatibility decisions and recovery policy | MMIO, DMA, page tables, IRQ programming, context switches or GPU submission |
| Hardware mechanisms | Pytyliki | Boot/kernel native path, processor topology, run queues, timers, interrupts, memory pinning, DMA/IOMMU, device queues and native drivers | Game catalogue, shell UX or user-level compatibility policy |
| Hardware and driver evidence | Pytyliki and OPlague | Read-only processor/device snapshots and driver-package identity/signature evidence | Arbitrary driver installation or policy mutation |
| Stream mathematics | Kaskad | Reusable unit, bounded-stream and transformation semantics | DAK session state, hardware registers or duplicate resource ownership |
| Game services | DAK | Profiles, authenticated process membership, shader artifact index, VWE lifecycle, telemetry aggregation and update orchestration | Direct access to privileged kernel state |
| Shell and overlay | DAK user-space | Game shell, workstation shell, HUD and user interaction | Privileged device access or direct kernel memory mapping |

The only allowed flow is:

    Pytyliki hardware facts + OPlague driver evidence
        -> versioned DAK snapshots and contracts
        -> Reaper policy decision
        -> explicit dak-kapi request
        -> Pytyliki identity/capability/bounds verification
        -> native mechanism

For non-privileged presentation:

    DAK service -> dak-svc-api -> game shell / workstation shell / overlay

For compatibility:

    VWE process -> dak-compat-abi -> revocable graphics/audio/input capabilities

For updates:

    dak-update-api -> verified inactive slot -> health gates
        -> atomic boot selection -> previous slot retained for rollback

No repository imports another repository's implementation as an authority. Repositories exchange versioned schemas, immutable snapshots, stable artifact IDs and ABI compatibility evidence. This prevents circular dependencies and duplicated domain logic.

## 3. Kernel and scheduler — Chronos / Hyper-Game Mode

### 3.1 SchedulerContext ABI

The scheduler context is a versioned snapshot of topology and game-session generation. The following C17-shaped record documents field layout only; it is not a new C implementation. New native mechanisms remain Pytyliki-owned.

    typedef struct SchedulerContext {
        uint32_t struct_size;
        uint16_t abi_major;
        uint16_t abi_minor;
        uint64_t topology_generation;
        uint64_t session_generation;
        uint64_t current_time_ns;
        uint32_t online_cpu_count;
        uint32_t reserved;
        uint64_t p_core_mask[8];
        uint64_t e_core_mask[8];
        uint32_t max_runqueue_depth;
        uint32_t flags;
    } SchedulerContext;

Every request carries a caller identity derived from trusted kernel task state, topology generation, session generation, deadline and capability set. A stale generation, unknown ABI major, invalid mask, unsupported feature or expired deadline is rejected before it reaches a hardware mechanism.

### 3.2 Hyper-Game scheduling law

Work classes have an immutable safety order:

1. kernel-critical: exceptions, fault containment, interrupt completion and kernel safety. Never suspended or starved by game mode.
2. input-render: input completion and display/present dependencies. P-core preferred.
3. foreground game: only processes in a trusted active session. P-core preferred, bounded fallback only when policy permits.
4. interactive: shell interaction and session coordination; retains service when focus is lost.
5. background: E-core preferred; suspend, cap CPU or defer non-critical I/O according to an explicit profile.
6. maintenance: E-core preferred and deferred during gameplay unless required for system safety.

The active session is established from trusted process ancestry and foreground ownership. Executable basename, command line, user-supplied PID or app declaration is not authority. A game process cannot mark itself kernel-critical.

For hybrid CPUs, Pytyliki publishes a versioned topology snapshot including logical CPU ID, physical core ID, P/E/uniform classification, SMT relationship, ISA features, capacity, queued cost, online state and thermal/power constraints. A read-only probe such as pytyliki_probe_cpu() is the provider API shape, not a claim that this symbol is already implemented.

Placement algorithm:

1. Validate snapshot and its generation.
2. Filter offline CPUs, disallowed affinity and missing ISA features.
3. Rank candidate core class: game/input-render/kernel-critical prefer P; background/maintenance prefer E; interactive uses policy fallback.
4. Compare normalized queued load using integer cross multiplication.
5. Break ties by lower logical CPU ID.
6. If no candidate fits the requested capacity, return backpressure; do not silently violate a required affinity.
7. Pytyliki rechecks topology, caller capability and thermal headroom before applying pinning or migration.

The new Reaper module duckos/gaming/hyper_game_mode.rpr implements the deterministic policy selection and optional-work decisions. It does not perform a context switch or pin a thread.

### 3.3 Input-driven reservation

A bounded input forecast carries sample count, median interval, burst span, confidence in permille, CPU reserve in microseconds and VRAM reserve in bytes. Admission requires at least four observations and confidence of at least 700/1000. CPU intent cannot exceed half of the frame budget; VRAM intent cannot cross the protected reserve. Low-confidence or over-budget forecasts are deferred. Every native reservation must include a generation, deadline, expiry and explicit release path.

Prediction is advisory. It cannot allocate memory, evict a texture, suspend a task or override audio/interrupt deadlines.

## 4. Graphics — Direct Metal and Direct Frame Access

### 4.1 Native frame path

A native game receives a capability-scoped Vulkan/device interface and owns its swapchain, queue synchronization and resource lifetimes. The preferred presentation path is direct scan-out or an independent hardware plane where supported and compatible with the current display mode. Otherwise, the display service composes a bounded surface set.

DWM is a Windows compositor and is not a DAK dependency. DAK's Direct Frame Access means that the native game does not require a Windows desktop compositor in its presentation path; it does not mean bypassing DAK's memory safety, display ownership, GPU validation or isolation boundary.

ExecutionFrame binds frame ID, session generation, input sequence, monotonic input timestamp, refresh target, CPU budget, VRAM budget and display generation. Each submit/present record is associated with this frame identity. Stale generations and missed deadlines are explicit outcomes.

### 4.2 DX-Native compatibility

Vulkan is the primary explicit cross-vendor graphics backend. A D3D12 title runs through an isolated compatibility runtime when native D3D12 execution is unavailable. The compatibility layer must preserve D3D12 resource states, descriptor heaps, command-list/queue ordering, fences, barriers, residency rules and feature queries.

DXIL-to-SPIR-V is a compiler/runtime transformation, not a one-to-one syscall mapping. Shader model coverage, vendor extensions, atomics, wave operations, resource binding and precision semantics must be checked against an explicit capability matrix. An unsupported feature selects a visible fallback or rejects the title; the adapter must not silently change rendering semantics.

Shader cache identity binds the game build, shader/asset digest, GPU architecture, compiler identity and driver ABI. Cache artifacts are content-addressed and rejected when any identity component changes. A precompile state is one of pending, warming, ready, fallback-jit or rejected. Compilation work is lower priority than frame submission and is never allowed to consume the protected frame budget.

### 4.3 Predictive VRAM streaming

For each asset, the prefetch policy consumes camera velocity, asset displacement, a bounded prediction horizon, asset byte size and priority. Positive fixed-point projection identifies assets along the camera trajectory. Admission checks remaining VRAM after a protected reserve for render targets, descriptors, active resources and recovery capacity.

The new frame_pipeline.rpr produces prefetch intent only. The native memory manager decides whether to allocate, map, upload or evict. Under pressure, DAK drops speculative prefetch first; it never evicts an in-flight render target to satisfy a prediction.

### 4.4 Overlay budget

The HUD owns a preallocated bounded GPU region and a low-priority submission budget. An independent hardware plane is used only when supported by the display and driver. If the budget is exceeded, or p99 frametime regresses beyond the agreed threshold, the overlay is suppressed. A zero-FPS-impact promise is not an acceptance criterion.

## 5. Input and audio — bounded real-time path

### 5.1 Input interrupts

The interrupt top half acknowledges the device, captures a fixed-size monotonic timestamp and event descriptor, then queues bounded deferred work. It must not allocate, parse unbounded input, call UI handlers, perform filesystem I/O or wait on a contended lock. Device decoding and mappings execute in a bounded deferred context.

Polling overrides and interrupt coalescing are device-scoped. They are admitted only when the USB host, controller firmware, device descriptors, thermal and power envelope support the requested rate. No global interrupt masking is permitted. Input priority never suppresses kernel faults or audio deadlines.

### 5.2 SignalVault audio ring

SignalVault is a preallocated, non-pageable ring with explicit capacity, producer/consumer cursors, sequence generation, sample rate, channel count and period size. Producer owns the write cursor; consumer owns the read cursor. Publication uses release ordering and consumption uses acquire ordering. Wrap arithmetic and queue bounds are checked.

The steady-state path has no heap allocation and no payload copy. DMA requires device-scoped pages, IOMMU permissions, architecture-correct cache coherency and revocable mapping lifetime. "Kernel bypass" means avoiding unnecessary kernel mediation after a secure queue has been established; it does not mean allowing an untrusted process to program DMA or map arbitrary physical memory.

The new signal_vault.rpr validates queue accounting, backpressure, underrun and HRTF backend capability. It does not pin pages, program a device or provide DSP execution.

### 5.3 HRTF selection

HRTF backend is selected from verified capabilities: vector CPU, GPU compute or a declared audio DSP. CPU vector work is admitted only when ISA and frame/audio budgets permit it. GPU compute work is scheduled without blocking the critical graphics queue. DSP use requires a supported device ABI. Missing hardware capability results in an explicit software fallback or feature disablement; the OS never claims hardware acceleration solely because the profile requested it.

Kaskad owns reusable stream mathematics and unit conventions. DAK owns the device bridge, queue lifecycle and session state. Payload ownership transfers only at a successful queue publication boundary.

## 6. Nexus Bridge — VWE and anti-cheat trust

### 6.1 Virtualized Windows Environment

VWE is a capability-isolated compatibility process with a distinct address space, restricted filesystem roots, bounded registry emulation, explicit network-port allowlist and separate runtime ABI. It cannot load kernel drivers, map arbitrary physical memory, access raw PCI configuration or write kernel state.

GPU access is a revocable per-process lease. The lease binds process identity, GPU device, runtime ABI, command queue, IOMMU mapping and reset domain. GPU reset or runtime failure revokes the lease and quarantines the affected queue. Other device queues remain available where hardware reset topology allows it.

VWE is not a promise of universal Windows compatibility. User-mode anti-cheat still requires vendor compatibility. Kernel-mode anti-cheat requiring an unsupported driver is classified as incompatible. DAK does not spoof attestation, hide a hypervisor, bypass anti-cheat or disable Secure Boot.

### 6.2 PactResult and attestation

Secure Boot establishes the firmware trust root. Measured boot records firmware-to-bootloader-to-kernel measurements, preferably into TPM-backed registers. A trusted Pytyliki verifier validates kernel image signatures, native driver signatures, module ABI, policy version, IOMMU state, GPU lease and evidence freshness. The provider signs a freshness-bound attestation envelope.

Reaper consumes the envelope and adjudicates policy. A boolean supplied by an app, shell, game profile or untrusted service is not proof. PactResult distinguishes invalid evidence, stale evidence, untrusted boot/driver chain, missing IOMMU, absent GPU lease, ABI mismatch and unsupported kernel anti-cheat.

The new vwe_policy.rpr defines decision semantics only; cryptographic verification and signature provenance must be provided by the native trust provider.

## 7. Shell — game and workstation contours

The game shell is controller-first and reduces the active service set to launch, input, display, audio, networking, security and session telemetry. It does not run optional indexing, update scans or desktop animations on latency-critical cores.

The workstation shell is a modular desktop with window management, application discovery and accessibility services. Both contours share one session service and versioned display/input/audio contracts. Transitions gaming -> workstation and workstation -> gaming are explicit, generation-bound and reversible. A game losing focus enters a background session; it is not silently terminated.

The overlay is a DAK user-space client of dak-svc-api. It may read approved telemetry and submit bounded overlay commands through a graphics capability. It may not map kernel memory or directly mutate the GPU driver's privileged state.

## 8. Versioned contracts and API boundaries

The registry is contracts/game-first.v1.json. Each contract has a JSON Schema, example fixture, owner, version and lifecycle status. Initial status is draft; CI passing both schema and Reaper tests advances it to contract-tested. Kernel-enforced requires a Pytyliki implementation and independent native evidence. Host-enforced applies only to a user-space behavior and needs a host-side test. A schema test alone cannot promote a contract to kernel-enforced.

| Contract | Purpose | Owning fact/provider |
|---|---|---|
| dak.game-profile.v1 | Launch mode, core preference, frame target, background throttle, I/O, input, network and overlay policy | DAK game service |
| dak.frame-telemetry.v1 | Frametime distribution, input-submit latency, optional photon estimate, audio underruns and resource pressure | Frame/input/audio providers |
| dak.hardware-topology.v1 | CPU hybrid classes, ISA, GPU/display, PCIe/USB, NVMe, input and audio inventory | Pytyliki; OPlague driver evidence |
| dak.shader-compat.v1 | Artifact identity, precompile state and VWE sandbox boundary | Graphics compatibility service |
| dak.slot-release.v1 | Signed A/B image, health gates and fallback slot | Update/boot provider |

API contracts:

- dak-kapi: compact fixed-layout binary records with ABI major/minor, struct size, request ID, generation, bounded payload length and monotonic deadline. Kernel-originated events and privileged requests use authenticated endpoints. The native provider checks caller identity, capability and bounds independently.
- dak-svc-api: authenticated local IPC between game daemon and shell. It exposes profile lookup, gaming/workstation transitions, shader warmup requests, telemetry snapshots and rollback requests. It is not a kernel memory interface.
- dak-compat-abi: versioned capability ABI for isolated runtime graphics/audio/input/filesystem access. A crashed compatibility process cannot own or corrupt service state.
- dak-update-api: verifies image hash/signature, prepares the inactive slot, records health gates and requests atomic boot selection. The prior slot remains bootable until post-boot health has passed.

Binary records never carry user-controlled pointers. Shared-memory queues carry generation and producer/consumer sequence. The producer owns a record until publication; the consumer owns it after successful dequeue. Revocation invalidates leases before pages or device queues are reused.

## 9. Failure isolation

| Failure | Required containment |
|---|---|
| Game process exits | Revoke game-only reservations and restore session policy |
| VWE/translation process crashes | Revoke process GPU lease; restart only after queue quiescence |
| GPU driver fault | Quarantine affected queue/device; preserve unrelated input/audio where reset domains allow |
| Audio underrun | Increment counter, perform bounded recovery and preserve device safety |
| Input device disconnect | Quarantine that device; do not terminate the game or unrelated devices |
| Shader artifact mismatch | Reject cache entry and compile/fallback outside the frame-critical budget |
| Stale topology generation | Reject the placement request and refresh the trusted hardware snapshot |
| Invalid attestation | Deny compatibility GPU lease and report the exact PactResult |
| Failed update health gate | Keep the previous slot selected and record rollback reason |

A peripheral driver fault must not bring down the game process or unrelated services. This requires process isolation for user-space drivers and fault containment/reset domains for native drivers. A kernel-mode driver bug can still crash a kernel until the native architecture supplies verified isolation; the spec does not pretend otherwise.

## 10. End-to-end launch sequence

1. The shell selects a game and asks dak-svc-api for its profile.
2. The service validates dak.game-profile.v1 and compares it with the latest signed Pytyliki topology snapshot.
3. The service checks dak.shader-compat.v1. A ready artifact is reused only when its full key matches; otherwise warming happens in the background.
4. The process identity provider establishes the owner/foreground process tree. Reaper validates session admission and work classes.
5. The service requests Hyper-Game policy through dak-kapi. Pytyliki rechecks identity, topology generation, affinity, capability and thermal limits before any native placement.
6. The game receives explicit graphics and audio leases. Input/audio queues are initialized with bounded descriptors and independent failure domains.
7. Every frame emits ExecutionFrame identity and frame telemetry. VRAM prediction remains advisory until the native allocator admits it.
8. On a driver fault, affected leases are revoked and the component is quarantined; unaffected input/audio/display paths continue where hardware reset domains permit.
9. On exit, session generation advances, reservations and leases are released, the previous scheduler/resource snapshot is restored and a telemetry summary is sealed.
10. A signed inactive slot is activated only after image integrity and all health gates pass. Failure selects the previous slot.

## 11. Implementation sequence and evidence gates

| Stage | Deliverable | Required evidence | Current increment |
|---|---|---|---|
| 1 | Versioned game/profile/topology/telemetry/shader/slot schemas | JSON Schema positive and negative fixture tests | Schemas and representative fixtures added |
| 2 | Hybrid CPU, input forecast, ExecutionFrame, VRAM, SignalVault and VWE policy | Reaper tree-walk and VM conformance | Policy modules and regression assertions added; CI pending |
| 3 | Pytyliki topology probe and per-CPU scheduler | Native build, QEMU, multicore stress and topology-generation tests | Not implemented |
| 4 | Vulkan queue/present backend, GPU memory manager and direct scan-out | GPU conformance, display trace, frame-time distributions | Not implemented |
| 5 | Input interrupt path and audio DMA ring | IRQ latency, audio underrun and device fault injection | Not implemented |
| 6 | VWE runtime and signed attestation provider | Sandbox escape tests, signature-chain and vendor compatibility evidence | Not implemented |
| 7 | Overlay hardware plane, dual shell and A/B slot service | Overlay on/off p99 comparison, focus transition and rollback tests | Not implemented |

An initial DAK-owned host/user-space C17 Game Engine Core now exists as a separate bounded 2D simulation slice. It does not change the unimplemented status of the Pytyliki topology/scheduler, Vulkan/GPU, interrupt/audio-DMA, VWE or overlay gates below.

Performance acceptance uses the same hardware, firmware, game build, scene, driver, display mode, refresh/VRR state, power profile and thermal envelope. Publish p50/p95/p99 frametime, 1%/0.1% lows, input-to-submit, input-to-photon only when directly measured, audio underruns, VRAM pressure and driver restarts. Estimated photon timing must be clearly labelled as an estimate and include the estimator identity.

## 12. New policy modules

- duckos/gaming/hyper_game_mode.rpr — P/E core preference, normalized-load tie breaking, optional background policy and input reservation intent.
- duckos/graphics/frame_pipeline.rpr — ExecutionFrame validation, frame budget, directional VRAM prefetch and overlay budget.
- duckos/audio/signal_vault.rpr — bounded SignalVault ring accounting and HRTF capability admission.
- duckos/security/vwe_policy.rpr — evidence validation, GPU lease policy and anti-cheat compatibility result.
- duckos/gaming/session.rpr — existing trusted session identity, task admission and lifecycle.
- contracts/game-first.v1.json — canonical cross-boundary registry.

The modules above are policy and conformance artifacts. Native hardware mechanisms are promoted only after Pytyliki owns their implementation, tests and evidence.

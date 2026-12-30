# DAK architecture

## Product boundary

DAK is a Reaper-first operating-system implementation. Reaper owns the source-language semantics and system policy. Native platform code is a narrow, auditable boundary for operations that require privilege or architecture-specific instructions.

The policy layer remains Reaper-first. A narrow freestanding C11 x86_64 entry bridge now provides the privileged firmware boundary needed for an experimental bootable stage-0 image; it translates Limine handoff data into the existing Boot Info v1 contract. It does not make the Reaper reference policies into a scheduler or kernel runtime.

## Cross-repository integration graph

The four peer repositories remain independent Git submodules pinned at exact commits. The machine-readable map is [integration-graph.v1.json](../federation/integration-graph.v1.json), validated by [validate_ecosystem.mjs](../tools/validate_ecosystem.mjs) in repository-federation CI. The graph distinguishes working host interoperability, a Reaper policy adapter that still requires trusted native ingestion, and documented interfaces without a consumer. A submodule checkout or release payload is not evidence of kernel integration.

See [x86-64 GDT/TSS/IST bootstrap v1](X86_64_GDT_TSS_IST_V1.md) for the owned bootstrap segmentation and exception-stack layout.

## Layer model

| Layer | Responsibility | Current state |
|---|---|---|
| Reaper language core | system policy, service logic, deterministic decisions | executable on reference runtime |
| Boot contract | ordered startup phases and recovery transitions | Reaper reference contract; stage-0 firmware handoff also exists |
| x86_64 segmentation/IST | owned GDT, bootstrap TSS, RSP0 and dedicated double-fault/NMI/page-fault stacks | installed during boot; one bootstrap CPU only, no Ring 3 transition or APIC setup |
| Memory contract | range validation, 64-byte arenas, frame reset and SoA sizing | Reaper policy plus C Boot Info v1 validation and a native early frame allocator; page tables and reclaim remain pending |
| Kernel invariant helpers | monotonic-step checks, exact page conservation, bounded wait-graph cycle detection, queue/range limits, capability subset, watchdog decisions, idempotent transitions and CRC-32 | freestanding C11 helpers are linked into the boot image and covered by native CTest; only frame-accounting validation is currently called by the bootstrap allocator |
| Scheduler policy | stable priority/deadline choice and least-loaded worker selection | implemented as Reaper contract; no context switch or work stealing |
| Graphics and compositor | validated 32-bpp scanout, bounded ARGB surfaces, alpha blending, clipping and stable z-order | software compositor linked into Stage 1 boot path; application-window lifecycle and GPU backend remain pending |
| IPC and UDB bus | bounded queues, byte accounting and explicit backpressure | Reaper policy plus a tested C11 duplex endpoint queue with DABI64 frame validation; scheduler/syscall delivery and shared-page mapping remain pending |
| Capability and trust layer | explicit grants, attenuation, validation and quarantine | Reaper policy plus a native C11 token broker with object scope, attenuation, generation checks and revocation; syscall-path enforcement still pending |
| BAV Security | signed declarative detection bundles, isolated scan worker, policy broker and reversible quarantine | bundle v1 format/schema specified; scanner, verifier, quarantine and enforcement not implemented |
| DAKDriver boundary | driver ABI, package metadata and resource-conflict policy | descriptor policy implemented; signature verifier and device discovery pending |
| Service supervisor | finite restart budget | policy implemented; process manager pending |
| Semantic store | graph-reference checks, journal sequence and deterministic LWW register | contract implemented; BLAKE3 and persistent CRDT graph pending |
| Three media | choose CPU, accelerator or node-mesh policy | deterministic selector implemented; execution backends pending |
| Telemetry | bounded system samples, Reaper OPlague GPU snapshot consumer and normalized DAK policy adapter | Reaper validates explicit v1 snapshots in user space; trusted DAK native ingest/provenance, native sensors and non-NVIDIA providers remain pending |
| Desktop | Black/white/yellow Mora design contract, Reaper UI policies and a Qt 6 Widgets host-native shell | host-native app windows are separate from the still-pending DAK compositor/renderer |

## Startup contract

The required sequence is:

`reset → firmware → memory → interrupts → scheduler → ipc → drivers → services → desktop`

An out-of-order transition is rejected by the Reaper reference contract. The experimental native boot path validates firmware data, creates the owned bootstrap GDT/TSS and loads exception gates 0..31. Dedicated IST1/2/3 stacks are assigned to double fault, NMI and page fault. It still does not run the full phase sequence, enable external interrupts, create user address spaces, schedule tasks or start services.

## Primary kernel integrity contracts

[Native kernel integrity contracts v1](NATIVE_KERNEL_CORE_V1.md) adds a Reaper policy gate for the primary native kernel, immutable verification snapshots, advisory condition predictors, exact-set installation completion and a unified application code/byte/memory/sector layout.

The verification record is `[model_id, version, revision, digest, state, epoch]`. It transitions from draft to frozen to installing to installed. Updates create a new monotonic draft; they do not mutate a frozen or installing snapshot. A failed installation can return to draft only after a matching snapshot and externally verified rollback are supplied.

Predictors carry the ruleset revision, installation epoch and expiry tick. They are hints only: a fresh native check must still run at the commit boundary. Install completion is an exact set match, with duplicate, missing or failed operations rejected.

The sectorization contract binds application manifests, `u8le-v1` executable bytes, page-aligned non-W+X memory regions and bounded 512/4096-byte storage extents to the same ruleset revision and digest.

These modules run as Reaper reference contracts. The manifest continues to mark hardware execution false and freestanding Reaper code generation unqualified. No kernel lock, cryptographic digest, page mapping, block write, installer or process runtime is claimed until a native backend implements and verifies those boundaries.

## Memory habitats and SoA

The memory contract uses an exclusive upper bound and validates ranges before a future native allocator may touch memory. The arena model stores:

`[base, cursor, limit, generation]`

A new frame or event transaction reserves aligned spans and resets the cursor as one state transition. The current policy uses a 64-byte alignment boundary, matching the source specification's cache-line target. SoA layout computes padding to a supplied lane width and checks the resulting byte budget.

The bootstrap frame allocator now counts free, allocated and reserved complete RAM pages separately and validates `free + allocated + reserved = managed` before committing initialization or an allocation. The same invariant is checked after the first bootstrap allocation. Native helper routines also provide bounded cycle detection and common resource checks, but the wait-graph helper is not yet wired into a live kernel lock manager.

The Reaper arena and SoA rules remain arithmetic and lifecycle contracts, not physical page allocation. Page tables, MMIO mapping, DMA pinning, NUMA allocation, static ownership analysis, FBIP reuse and actual reclamation remain native-backend work.

## Scheduling, flock and flow control

Tasks use `[id, priority, deadline, state]`. The policy chooses the highest-priority runnable task and uses the earliest deadline as a deterministic tie-breaker. A separate flock selector chooses the least-loaded eligible worker by comparing load/capacity ratios without floating-point division. Neither function starts a thread, preempts a task or steals a live stack.

IPC queues have a caller-supplied capacity. A full queue returns `backpressure` and leaves state unchanged. The UDB byte-stream contract accounts capacity, occupied bytes, producer/consumer sequence and a high watermark. It models admission and release only; there is no shared-memory mapping or zero-copy transfer yet.

## Security and DAKDriver

A capability is an explicit string token in the current reference contract. Child grants must be a subset of the parent's grants. External input moves from `untrusted` to `validated` only after an explicit successful validation result; a failed check moves it to `quarantined`. Even validated data still needs the requested capability.

DAKDriver device descriptors record a device identity, bus, resource range, IRQ and IRQ sharing policy. The orchestrator rejects overlapping resource ranges and conflicting exclusive IRQ assignments. Driver packages are approved only when metadata matches the device bus, target architecture, ABI and granted capabilities.

**Signature boundary:** the current package record contains a boolean supplied by the caller to represent a signature-verification result. DAK does not yet perform cryptographic verification, scan PCI/USB/ACPI, parse platform driver packages, load modules or modify the host driver store.

## BAV Security boundary

Keep three security capabilities distinct:

1. **Beelzebul repository assurance in Reaper:** the 66-rule read-only repository scanner and CI workflow inspect tracked source/configuration, paths and repository metadata. This is developer/supply-chain assurance, not endpoint malware protection or process-memory scanning.
2. **BAV defense-context taxonomy:** Reaper's dakos.bav.defense-context.v1 policy and security/defense-context.v1.tsv catalog return descriptive topic tags only. A context match MUST NOT increase malware confidence, create a malicious verdict, block a build or execution, quarantine/delete content or revoke a capability. The Java classifier described by Reaper documentation still requires source-path and CI evidence confirmation before it can be marked delivered.
3. **DAK endpoint BAV:** the signed .bav security-bundle format is specified below; the scanner, cryptographic verifier, quarantine store and enforcement broker remain planned.

The .bav suffix is reserved for Beelzebul AV declarative detection bundles. Version 1 is specified in [BAV_SECURITY_BUNDLE_V1.md](BAV_SECURITY_BUNDLE_V1.md) and structurally described by [bav-security-bundle.v1.schema.json](../schemas/bav-security-bundle.v1.schema.json). The signature is intended to cover the RFC 8785 canonical JSON document with the signature property removed; actual verification requires a pinned local trust store and native Ed25519 verifier.

The planned scanner is a restricted user-space worker. It will inspect file handles using bounded parsers and deterministic declarative rules. It will not execute content or rules. A separate broker will own quarantine, execution/install denial and any on-access enforcement. These actions require kernel-enforced capabilities and real filesystem/process hooks; a Mora panel, Reaper reference policy or JSON schema cannot provide that enforcement. No current malware scanner, signature verifier, quarantine engine or real-time protection is claimed.

The Reaper proposal that used .bav for Buffer Allocation & Validation conflicts with this ownership. The buffer specification is renamed .bufspec and must be reflected in a separate Reaper registry/schema change before being advertised as supported.

## Semantic storage and deterministic merge

A graph node is represented as `[content_hash, payload_kind, dependencies]`. The module validates that the new hash is not already present and that dependencies reference known nodes. Event records use monotonically increasing sequence numbers.

The CRDT module currently implements one narrowly defined operation: a last-writer-wins register ordered by Lamport clock, actor ID and deterministic textual tie-break. It is not a complete CRDT hypergraph, and it does not provide durable storage, structural sharing, BLAKE3 hashing or general multi-user synchronization.


## Tier 13 — Infernal Core on Reaper

The Tier 13 proposal is integrated as DAK-owned Reaper policy modules, not as a second kernel or a new privileged ABI. The bounded observation model, code-tier admission policy, capsule checkpoint/restore policy and federation peer-admission policy live in `policy/specs/{kernel,runtime,applications,network}/`; `policy/specs/system/tier13.rpr` combines their readiness evidence. The normative mapping and limitations are in [DAK Tier 13 Reaper Implementation v1](DAK_TIER_13_REAPER_IMPLEMENTATION_V1.md).

These policies execute on the Reaper reference runtime and VM. They do not establish omniscient hardware monitoring, a JIT compiler, biological consciousness transfer, a blockchain or live P2P execution. DAK's native providers remain separately qualified; remote execution is still disabled in the current Reaper backend binding.

## Three execution media and telemetry

- **Land / CPU:** predictable scalar and branch-heavy work.
- **Water / accelerator:** large, dense batches when an accelerator is available.
- **Sky / node mesh:** only when a remote worker is explicitly available.

The selector is policy only. It does not submit GPU work, serialize a graph, open a socket or migrate an executing task. Telemetry validates externally supplied samples, keeps a bounded history and classifies values against caller-supplied warning/critical thresholds. It does not read thermal, power, DPC/ISR or device sensors.

## Mora visual and interaction contract

The shared DAK/Mora shell uses the black/white/yellow product identity and semantic status colors defined by the current Mora design tokens. Reduced Motion suppresses non-essential transitions. UI policy and a frame-time classifier are design/reference behavior, not evidence of native rendering performance.

The [interaction and ergonomics standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) is normative for browser and native surfaces. It covers keyboard-first operation, focus, pointer/touch targets, window and workspace behavior, density, text scaling, accessible semantics, asynchronous feedback, drafts, Undo, error recovery, privacy and measurable usability. The native implementation must be verified separately for each supported platform.

## Mora native host adapter

Mora now has a separate host-native application built with Qt 6 Widgets. It uses the host operating system's normal top-level window, focus, input and decoration path; no browser engine or HTML surface is embedded. The launcher reads the versioned local application catalogue, stores Poi drafts in local application settings, and opens read-only folder metadata in Abriganza only after the user selects a folder. VentuSample's waveform is explicitly a visual sample; no audio engine or device routing is implied.

This is a native host application, not yet the native DAK desktop session. It is not launched by the Stage 1 kernel and does not create DAK processes, map framebuffer pages, manage host devices or enforce kernel capabilities. The browser shell remains a reference preview. Kernel-owned window management, compositor, input routing, font shaping, accessibility services and a freestanding Reaper UI runtime remain pending.

## Native bring-up gates

1. Experimental x86_64 firmware boot and Boot Info v1 handoff through the pinned Limine protocol (stage 0; not a complete OS).
2. Reaper freestanding target specification and stable calling convention.
3. Native code generation for the required Reaper subset and a supported freestanding ABI.
4. Page allocator, interrupt descriptors and timer source.
5. Context-switching scheduler and process address spaces.
6. Capability-enforced IPC, shared-page transport and driver isolation.
7. Device enumeration, signature verification and verified package store.
8. Persistent semantic graph and crash-safe event journal.
9. Graphics backend and compositor.
10. Installer, production image qualification and recovery.

Each gate needs a conformance suite and target hardware or emulator evidence. Do not skip a gate by relabelling a reference-runtime test as a hardware test.


## First-party system services

DAK owns four Reaper-first system-service policy modules: Installer, Driver Runtime, Package Manager and Update System, plus a shared Reaper audit-journal contract. They reuse the current capability, VFS, device-resource, architecture and memory contracts rather than duplicating those primitives.

The service graph is:

```text
Reaper policy contracts
  ├─ Installer ──> verified image + recovery + A/B layout plan
  ├─ Driver Runtime ──> signed descriptor + device match + isolated lifecycle plan
  ├─ Package Manager ──> verified manifest + dependencies + bounded payload-path plan
  ├─ Update System ──> signed manifest + anti-rollback + inactive-slot plan
  └─ Audit Journal ──> bounded request/action/outcome records + monotonic sequence
                         |
             Future privileged DAK providers
                         |
       DABI64 + capabilities + VFS + transaction journal
                         |
        Kernel / storage / device runtime / boot control
```

The Reaper policy modules are policy-only. The `verified` trust state must come from an authenticated cryptographic provider; policy code cannot turn an untrusted string or digest into publisher trust. Native providers must re-check identity, capabilities and state at the privilege boundary. No disk or device mutation is implied by these contracts. See [DAK System Services v1](DAK_SYSTEM_SERVICES_V1.md).


## Runtime capability completion

Duck uses Runtime Capability Completion (RCC) when a user activates an action whose user-space implementation is partial or absent. The UI submits a typed, generation-pinned capability request. The user-space orchestrator resolves an existing implementation first, synthesizes missing contract details from verified UI/API/settings/device evidence, checks dependencies, and only then may prepare an isolated candidate. Reaper supplies deterministic policy decisions; the Capability Broker/Ledger authorize operations; Device Fabric supplies the actual device capability descriptor; Service Yard and the Module Registry own staged activation and recovery.

The candidate must pass contract/schema, ABI, provenance, sandbox, test, quota and rollback checks. New authority is never inferred from a click. After explicit approval, activation creates a new user-space module generation and switches to it atomically. Failure or revocation restores the previous generation.

RCC v1 refuses generated kernel, driver, firmware, boot, syscall and ABI changes. Such changes require the ordinary reviewed build and release process. It also refuses to advertise a hardware control not reported by the selected device and driver.

**Maturity:** the repository now contains the Reaper reference decision policy, its two-engine test fixture, a versioned request schema and the architecture contract. It does not yet contain a runtime generator, native job store, isolated compiler/loader, Mora integration or booted-kernel enforcement. The existing PCM contract has no concrete HDA/AC'97/USB Audio driver, so advanced headphone controls remain a future hardware-backed integration, not a currently working device feature. See [Runtime Capability Completion v1](RUNTIME_CAPABILITY_COMPLETION_V1.md).

## Native Runtime Capability Completion

The native RCC implementation adds a C11 user-space task/inventory core, deterministic descriptor-only code generation, a Linux bubblewrap C11 compiler and worker process, generation switching with lease-aware rollback, and a Mora System-page panel. The device inventory combines existing host providers and, on Linux, bounded read-only sysfs metadata for PCI, USB, input, DRM, audio, Bluetooth, block storage, power and hwmon classes.

This is host/user-space orchestration, not yet a booted-kernel service or native Duck Device Fabric enumerator. The generator can describe only operations already reported by trusted inventory; it cannot generate kernel, driver, firmware, boot or ABI behavior. Module activation requires a trusted receipt verifier and capability grant. The current headphone provider reports inspection/PCM only, so advanced controls remain blocked until an actual device/driver control API and live broker enforcement exist.

See [Runtime Capability Completion v1](RUNTIME_CAPABILITY_COMPLETION_V1.md) for the build pipeline, module ABI, sandbox limits, tests and remaining production gates.

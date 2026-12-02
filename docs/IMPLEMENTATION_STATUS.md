# DuckOS implementation status

Updated: 2026-11-24

> This file is the dated snapshot of capabilities supported by current source and verification evidence. It is not a future-work roadmap. Plan structure, document ownership and coordinated update rules are defined in the [Markdown and Roadmap Execution Plan](MARKDOWN_AND_ROADMAP_EXECUTION_PLAN.md) and [Unified Documentation Standard](UNIFIED_DOCUMENTATION_STANDARD.md). Documentation-only changes do not change implementation maturity.

## Implemented in Reaper source

- [x] Boot phase sequence validation and transition validation.
- [x] Signed-address range arithmetic, 64-byte frame arena and SoA budget calculations.
- [x] Deterministic ready-task selection by priority and deadline.
- [x] Deterministic least-loaded worker selection with bounded capacity.
- [x] Bounded FIFO message queue with explicit empty/full/backpressure states.
- [x] Byte-accounted UDB publication/consumption policy and high watermark.
- [x] Capability membership and child-set attenuation.
- [x] Untrusted/validated/quarantined input labels and effect-boundary policy.
- [x] Driver ABI descriptor, package metadata and resource/IRQ conflict policy.
- [x] Service restart decision with finite budget.
- [x] Content-addressed graph-reference shape and dependency validation.
- [x] Monotonic event journal sequence contract.
- [x] Deterministic last-writer-wins register merge.
- [x] CPU / accelerator / node-mesh policy selector and thermal profile.
- [x] Bounded telemetry history and warning/critical classification.
- [x] Tri-Color Duck palette, reduced-motion policy and frame-budget classification.
- [x] Reaper contract suite for tree-walk and VM execution, wired into GitHub Actions.

## Implemented host-side executable runtime

- [x] Bounded PE/DOS/ELF/Mach-O header inspection and architecture classification.
- [x] Private imported application store with ZIP path/size limits, per-file SHA-256 manifests and pre-launch integrity verification.
- [x] Windows host PE process creation, plus installed Wine and DOSBox adapter discovery on POSIX hosts.
- [x] Direct argv-based process creation with shell disabled, explicit launch approval, PID tracking and process termination.
- [x] Optional Linux bubblewrap filesystem/network namespace isolation for Wine/DOSBox; unisolated host launches require explicit approval.
- [x] QEMU guest disk registration with SHA-256 verification, snapshot-by-default boot and networking disabled by default.
- [x] Optional user-supplied DXVK archive installation into managed Wine prefixes with expected archive digest and installed-file verification.
- [x] Authenticated loopback API used by Mora Bridge; Windows CI executes a real PE host process.

These are host-side integrations. They do not provide kernel-level process isolation or prove that the DuckOS image boots.

## Partial or external boundaries

- [ ] Real frame/page allocator, page tables, MMIO and DMA.
- [ ] Actual preemptive scheduler, work stealing, fibers and OS-thread runtime.
- [ ] Shared-memory zero-copy IPC, wakeups and cancellation.
- [ ] PCI/PCIe/USB/ACPI enumeration and driver package parsing.
- [ ] Cryptographic driver signature verification and isolated driver loading.
- [ ] Sensor collection, hardware telemetry and DPC/ISR tracing.
- [ ] BLAKE3 hashing, persistent semantic graph, structural sharing and general CRDT synchronization.
- [ ] GPU command submission, DRM/KMS and accelerated compositor; the initial X11 compositor uses XRender.
- [ ] Freestanding native Reaper compiler/backend and self-hosted compiler.
- [ ] UEFI/BIOS bootloader, kernel entry point and a self-hosted DuckOS kernel image; a Debian Live userspace image recipe is now present.
- [ ] Process model, syscall ABI and kernel-enforced capabilities; userspace process supervision and a privileged UID capability broker are implemented separately.
- [ ] Package manager, init process tree, filesystem and installer.
- [ ] Audio engine and Wayland-compatible compositor; the native Tk settings panel remains a user-space utility, not a compositor-integrated system settings service.

## Evidence policy

A Reaper script passing on the reference runtime proves only that the script and its policy contract work on that runtime. It does not prove native code generation, privilege, device access, hard real-time latency or bootability.

## Windows compatibility foundation — 2026-11-23

- [x] Bounded, read-only PE32/PE32+ parsing for COFF/optional headers, section records, machine type and subsystem.
- [x] Static import-directory parsing with bounds checks and imported DLL inventory.
- [x] Local SHA-256 report for inspected PE files.
- [x] Per-application prefix directory skeleton with versioned manifest and symlink-aware validation.
- [x] Static DLL search-path diagnostics and a machine-readable dry-run launch plan.
- [x] CLI commands for inspection, prefix creation/validation, compatibility diagnostics and capability status.
- [ ] PE image mapping, relocations, import resolution, TLS, SEH/VEH and x86/x64 ABI.
- [ ] Native process manager, NT syscall/object model, Win32 API and kernel-enforced sandbox.
- [ ] DirectX/Vulkan, audio, input, network, device and launcher bridges.

The implemented foundation never executes a Windows binary and does not install drivers or runtime DLLs. See [Windows compatibility](WINDOWS_COMPATIBILITY.md) for the full 66-point traceability table and exact CLI use.

## DuckBridge runtime orchestration — 2026-11-23

- [x] PE inspection reuses the shared PE32/PE32+ parser, including section and import metadata.
- [x] ELF header inspection reports architecture, bitness and endianness.
- [x] Read-only runtime discovery for Wine, Proton, CrossOver, Bottles, Box64 and supported QEMU user-mode tools.
- [x] Purpose-aware backend selection and structured argv/environment planning for supported targets.
- [x] Versioned JSON plan schema and synthetic-file/runtime-stub test coverage.
- [ ] Native target process creation, compatibility-prefix management for third-party runtimes, sandbox enforcement and graphics/audio translation.

The runtime inventory and plan generator do not invoke a discovered runtime or target. Both execution_started and prefix_created are false in the versioned plan.


## Illidia game library and launcher — 2026-11-23

- [x] Versioned per-user game library with add, list and remove operations.
- [x] PE/ELF executable validation before a game is registered.
- [x] Real process launch for native matching-architecture ELF targets and detected Wine, Proton, CrossOver or Bottles backends.
- [x] Per-game compatibility-data directories for Wine and Proton, with WINEPREFIX or STEAM_COMPAT_DATA_PATH passed to the runtime.
- [x] Argument-vector process creation with shell execution disabled.
- [x] Optional GameMode and MangoHud wrappers and opt-in Proton WineD3D/esync/fsync switches.
- [x] Launch timestamps, optional exit-code collection and versioned library/launch schemas.
- [ ] Native NT/Win32 process execution, kernel-enforced process isolation and a native authenticated Mora host service.
- [ ] Automatic game/runtime installation, cloud saves, clip capture, achievements and native session Do Not Disturb integration.

The release bundle is a component archive, not a bootable image. Deployment plans are dry-run descriptions and do not write disks. HTTPS transport does not by itself establish UEFI Secure Boot. The Secure Boot plan therefore remains `ready: false`, and the cloud-format list records intended targets rather than completed conversions. See [DEPLOYMENT.md](DEPLOYMENT.md) for commands, boundaries and signing-key handling.


## Mora extended application suite — 2026-11-23

- [x] Register 13 additional app identities in the Mora launcher, app registry and shared panel router.
- [x] Provide local profile lists with safe text rendering and bounded entries for Orriganize, Olaab, Love-IL, Poi, Poi-2, Po-2 and GameCharager.
- [x] Provide SetupUP theme onboarding and a local completion marker.
- [x] Provide Abriganza archive filename/size inspection without extraction.
- [x] Provide Concrete Thump BPM/swing profile controls without audio playback or synthesis.
- [x] Provide Seu-Beu's user-operated sharing checklist without claiming encryption or identity verification.
- [x] Reuse local PE/ELF header inspection and SHA-256 helpers in GameCharager and EXEdotEXE without executing targets.
- [ ] Native implementations of the proposed DAK services, system-wide persistent storage, archive extraction, native audio, GPS/navigation, game process creation, OS installation and kernel-enforced capabilities.

These were partial browser-shell features. The native Mora launcher now exposes catalogue entries, while the corresponding native services remain partial or planned. The DAK package catalog remains at design maturity and does not indicate that those services ship in an OS image.


## Desktop application and bench contracts — 2026-11-23

- [x] Separate versioned catalogue for fifteen system utilities, with packaged copy, JSON Schema and validator.
- [x] Stable numbered launcher assignments, duplicate protection and structured launch requests.
- [x] Bounded streaming SHA-256 inspection and explicit unsigned approval bound to one exact digest.
- [x] A/B image-slot state machine with inactive-slot planning, verified-signature gate, native-backend requirement, boot confirmation and fallback state.
- [x] Board-profile validation, fresh-telemetry checks, profile-bounded per-rail power enable/setpoints/disable with telemetry read-back, PCIe/USB link, GPU/NPU and calibrated-probe interlocks, plus a fail-closed bench state machine.
- [x] Hash-chained append-only audit journal and serial-line capture with basic secret redaction.
- [x] Mora System Apps catalogue entry for the fifteen utility identities.
- [x] Host-side tests and CI catalogue validation.

The native Tk tool is a user-space utility. It is not a compositor, a boot-time shell, a kernel service or proof of a bootable DuckOS image. The Mora panel only links to the native command; it does not access host resources from browser JavaScript. See [Duck Desktop optimization](DESKTOP_OPTIMIZATION.md).


## Unified capability completeness gate — 2026-11-23

The shared [Engineering Evolution and Capability Completeness Standard](ENGINEERING_EVOLUTION_FRAMEWORK.md) applies to every Mora and DuckOS capability. A feature is complete only for its explicitly declared scope and only when source, tests, CI and documentation agree.

- Mora browser-shell behavior, local preferences and catalog entries are tracked separately from native DuckOS services.
- User-space maintenance utilities are not kernel services, a compositor, a bootloader, a driver manager or proof of a bootable operating-system image.
- Catalogued applications and proposed DAK services remain specifications until executable implementations and integration tests exist.
- Kernel, boot, process, filesystem, compositor, driver and capability-enforcement work stays partial or planned until the relevant native code and target-platform tests are present.
- Each release review must trace requirement → design → source → tests → CI → documentation → versioned contract and retain rollback or recovery evidence for risky changes.

The existing implemented/partial boundary list above remains authoritative. This standard does not promote any partial or planned subsystem automatically.


## Predictive security foundation — 2026-11-24

- [x] Versioned, bounded event model for process, file, network, memory, identity, registry, service, integrity, driver, mesh and sandbox observations.
- [x] Deterministic risk correlation for supplied events: file mutation bursts, entropy deltas, LOLBin launch context, credential-material access, process injection, integrity tampering, unverified driver observations, periodic beacon hints and multi-host indicator clusters.
- [x] Bounded parent-event causal chains, explainable indicator evidence and advisory risk recommendations.
- [x] Bounded in-memory flight recorder with sensitive-key redaction and causal-edge export.
- [x] Explicit managed-root regular-file snapshots with size/quota limits, path and symlink checks, SHA-256 verification and atomic replacement on restore.
- [x] Read-only SHA-256 component-manifest verification.
- [x] HMAC-authenticated mesh alert envelope creation, TTL validation and replay rejection; network transport and peer key provisioning remain absent.
- [x] Workload-aware scan scheduling hints that never suppress event collection or lower security thresholds.
- [x] Central Reaper security decision contracts and tests for risk levels, snapshot requirements, recovery authorization, mesh acceptance and quiet-mode overrides.
- [x] Native CLI surfaces for status, offline event analysis, explicit snapshots and integrity reports.
- [x] Reaper service-lifecycle contract registers the security service, dependencies, health/backpressure states and bounded supervisor restart.
- [x] Kernel security policy contract provides deny-by-default action authorization with per-action capabilities, fresh evidence, snapshot integrity checks and explicit approval for destructive operations.
- [x] System telemetry and IPC contracts enforce trusted sensor publishing and separate analysis-service read grants.
- [x] Driver ABI policy adds security-sensor admission gates for signature, publisher trust, revocation, image digest, architecture, capabilities and measured boot.
- [ ] Live native process, filesystem, network, identity, memory and kernel telemetry sensors.
- [ ] Native kernel-enforced policy broker, process termination/isolation, firewall actions and system-wide capability checks.
- [ ] Native implementation of the security telemetry ABI, trusted event source adapters and kernel IPC enforcement.
- [ ] Filesystem pre-operation filter/journal and crash-safe system-wide ransomware recovery.
- [ ] Hardware-backed memory protection, secure boot measurement and protected driver loading.
- [ ] Real sandbox execution, browser token integration, autonomous repair and mesh transport.
- [ ] End-to-end emulator/hardware validation and performance qualification.

The checked boxes describe implemented user-space policy and evidence services only. They do not represent active kernel protection. Refer to SECURITY_ARCHITECTURE.md for exact boundaries and native bring-up gates.



## Native C11 security foundation — 2026-11-24

- [x] Versioned fixed-width C11 event/evaluation ABI with bounded identifiers and explicit trust labels.
- [x] Fixed-capacity 128-entry event ring with no heap allocation in the ingestion path.
- [x] Fail-closed event validation, trusted-source enforcement, event ID deduplication and per-host sequence/monotonic-time ordering.
- [x] Native deterministic risk indicators for process injection, sensitive memory reads, credential material, protected-component tampering, unverified driver observations, file mutation bursts, entropy changes, malicious destinations, beacon hints, LOLBin context and cross-host IOC clusters.
- [x] Bounded causal ancestry and explainable advisory recommendation.
- [x] Separate deny-by-default C authorization API with least-privilege capability bits, fresh evidence/policy requirements, explicit destructive-action approval and verified snapshot/target conditions for restore.
- [x] CMake library and CTest regression target.
- [ ] Connect kernel/process/filesystem/network sensor callbacks to the native event ABI.
- [ ] Link the security foundation into a booted kernel/service image and enforce authorization at privileged syscall/device boundaries.
- [ ] Add a platform-native filesystem filter/journal, process sandbox and hardware-backed isolation.

The native C foundation is compiled and tested as a static library. It is not yet a kernel driver or boot-time enforcement mechanism.

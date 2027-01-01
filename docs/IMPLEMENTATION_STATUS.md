## D2 — x86_64 owned page tables and virtual-memory bootstrap — 2026-12-08

- [x] Freestanding boot path clones Limine's four-level hierarchy into DAK-owned page-table frames and switches CR3.
- [x] Enable EFER.NXE when supported and set CR0.WP; enforce read-only/NX requests and writable/NX data sections.
- [x] Verify text, rodata and data permissions, plus a live map/translate/unmap/release probe before emitting the boot success marker.
- [x] Add the exact page-table implementation to the host CMake/CTest graph, with strict C11 warnings and optional ASan/UBSan coverage.
- [x] Add tests for 4 KiB mappings, 2 MiB/1 GiB splitting, address canonicality, W^X policy, clone ownership and cleanup after allocation failure.
- [ ] Obtain passing host CTest and BIOS/UEFI QEMU Stage 2 runs on this commit before promoting D2 beyond partial.
- [ ] Add guard-region allocator APIs, demand paging, page-fault recovery, per-process address spaces, copy-on-write and SMP TLB shootdown.
- [ ] Separate ordinary RAM from MMIO/DMA mappings and define IOMMU ownership before device DMA is enabled.

**Maturity:** partial native D2 bootstrap. This is not a complete virtual-memory subsystem or userspace address-space implementation.

# DAK implementation status

## Helix Kernel Foundation v1 — 2026-12-10

- [x] Added a bounded physical buddy allocator with order-based splitting, sibling coalescing, exact-base free validation and accounting checks.
- [x] Added host tests for split/merge, aligned extents, exhaustion, invalid/double free and direct-map translation.
- [x] Added a boot-owned 256-page buddy arena from the physical frame allocator and a self-test gate in the x86_64 Stage 1 entry path.
- [x] Linked the existing fixed-capacity x86_64 scheduler and context-switch assembly into the freestanding Stage 1 ELF; initialized the bootstrap CPU as online without enabling interrupts.
- [x] Registered host CTest targets for the buddy allocator, scheduler policy and x86_64 context switch.
- [ ] Obtain passing host CTest, freestanding ELF/ISO build, and BIOS/UEFI QEMU smoke evidence for this branch.
- [ ] Add local APIC/IOAPIC and a calibrated timer before enabling preemption; add AP startup only after per-CPU GDT/TSS/IDT and stacks are allocated.
- [ ] Implement ring-3 entry/return, syscall stack switching, generation-bound process handles and kernel-enforced capabilities before executing user programs.
- [ ] Complete per-process VM, page-fault recovery, TLB shootdowns, VFS/storage/device discovery, DMA and driver isolation before describing DAK as a complete operating system.

**Maturity:** native x86_64 Stage 1 source integration. The buddy pool and scheduler core are included in the ISO source graph, but the kernel still halts after initialization. Timer preemption, SMP execution, user mode, syscall services, filesystem drivers and general hardware drivers remain unavailable.

See [DAK Helix Kernel Foundation v1](DAK_HELIX_KERNEL_V1.md) for the architecture, implemented boundaries and verification commands.

## Kavun Visual Web Search v1 — 2026-12-07

- [x] Added Reaper policy contracts for versioned OS migration capsules and system restore-point descriptors.
- [x] Enforced the policy sequence: trusted capsule admission → explicit consent/capability checks → restore-point storage preflight → durable verified restore point → payload staging → atomic commit gate → boot-health confirmation or linked rollback.
- [x] Added capsule/generation/manifest binding and negative conformance vectors for stale, untrusted, mismatched, non-durable and unauthorized states.
- [ ] Native capsule parsing, signature verification, system snapshot capture, durable storage/read-back, inactive-slot writes, boot integration and privileged recovery remain unimplemented.
- [ ] Reaper policy tests and VM/CI results are pending for this revision. A policy plan is not evidence that a real system restore point has been written.
- [ ] Illidia remains a user-session settings snapshot service and is not a system image or migration recovery provider.

See [DAK System Restore Points and Capsule Migration v1](DAK_RESTORE_POINTS_V1.md).


Updated: 2026-11-25

- [x] Registered all 130 desktop/OS surfaces under stable IDs in `dak/kernel/system_surface_130.rpr`, with domains and explicit `kernel-state-primitive` versus `provider-pending` maturity.
- [x] Added Reaper admission rules for operation capabilities, caller generation, monotonic request sequence, session lock state, workspace changes and window ownership.
- [x] Added fixed-capacity C11 kernel state for 16 workspaces, 64 windows, 32 notifications and 128 ordered events; includes create/configure/minimize/restore/show/hide/focus/close, workspace switching, authenticated session unlock, notification enumeration and event backpressure.
- [x] Registered the native core and a dedicated contract test target in the root CMake/CTest graph.
- [x] Added the state core to the freestanding x86-64 kernel Makefile and boot-time initialization path.
- [x] Imported the 130-surface Reaper conformance cases into `policy/tests/contract_tests.rpr`.
- [ ] Obtain passing root CMake/CTest, freestanding kernel build and Reaper tree-walk/VM CI runs for this branch.
- [ ] Connect DABI64 syscall dispatch to the core using process-derived principals and the native capability ledger.
- [ ] Implement the compositor, input routing, taskbar/notification UI, lock-screen UI, and user-session/service-supervisor lifecycle.
- [ ] Implement the remaining VFS, identity, settings, security, update, recovery, process, device, multimedia and power providers before marking their catalogue entries complete.

**Maturity:** partial native kernel state primitive plus Reaper policy catalogue. The boot path initializes an empty state store only; no interactive desktop, user process, compositor, filesystem, device backend or complete system-service suite is claimed.

See [DAK System Surface 130 v1](DAK_SYSTEM_SURFACE_130_V1.md) for the complete inventory, API, capacity limits, build commands and maturity matrix.

## Kavun Visual Web Search v1 — 2026-12-07

## Gaming system policy v1 — 2026-12-02

- [x] Added `DAK/gaming/session.rpr`: bounded game-session identity, task-class admission and deterministic selection, foreground/background priority behavior, frame-budget arithmetic, quiet-notification decisions, explicit-consent and pre-change-snapshot gates, and lifecycle transitions.
- [x] Added positive and negative Reaper conformance cases to `system_platform_tests.rpr`; the existing workflow executes the suite on the tree-walk engine and Reaper VM.
- [x] Registered the Reaper policy source in `.architecture/reaper-system-platform.v1.json` and documented its ownership and integration boundaries.
- [ ] Native scheduler, process ancestry, input/render execution, frame presentation, device QoS, notification delivery and reversible profile providers remain unimplemented. The new module is a reference policy, not kernel enforcement.
- [ ] Collect reproducible hardware frame-time distributions and input-to-display measurements before publishing performance claims.

## Repository architecture and governance — 2026-12-01

- [x] Added the machine-readable repository layout registry and JSON Schema: `.architecture/repository-layout.v1.json` and `schemas/repository-layout.v1.schema.json`.
- [x] Added a read-only Node validator and tests for physical-path existence, canonical identity, duplicate paths/IDs, planned-subsystem gates and path traversal.
- [x] Added structured GitHub issue intake, pull-request template, private security disclosure policy and pinned dependency/build documentation.
- [x] Corrected the integration graph host identity to `Ivan-VHS/DAK`.
- [x] Updated the repository profile to distinguish current canonical paths from planned subsystems and host-only surfaces.
- [ ] Select and add a root DAK project license before external redistribution. Third-party license notices remain separate.
- [ ] Verify GitHub remote rulesets: protected `main`, two approvals, signed commits, required checks, private vulnerability reporting and secret scanning. Tracked documents do not prove remote settings.

The layout validator checks repository structure and ownership metadata only. It does not prove a kernel capability, compile source, boot an image or replace QEMU/native tests.


## Ecosystem source and interface integration — 2026-11-25

- [x] DAK pins Reaper, Pytyliki, OPlague and VentuSample as four independent Git submodules with exact commits and preserved upstream licenses.
- [x] Release ISO pipeline builds/tests the four host workbenches and packages source, notices and checksums; host binaries are not kernel executables.
- [x] Reaper consumes Pytyliki C ABI v1 through an explicit absolute library path and checks ABI version before calls.
- [x] Reaper validates OPlague device snapshot v1 and DAK hardware inventory v1 for read-only audit workflows.
- [x] Machine-readable integration graph and Node tests verify source pins, licenses, interface artifacts and maturity labels.
- [x] Reaper policy adapter for normalized OPlague GPU telemetry v1 validates provider/mode/bounds and preserves unknown readings as absent.
- [ ] Implement trusted native JSON ingestion that verifies OPlague schema and canonical digest before constructing normalized Reaper records.
- [ ] Add publisher/build provenance verification; SHA-256 is not a signature.
- [ ] Implement a VentuSample pack-v1 Reaper consumer; the current metadata interface remains specified-only.
- [ ] Connect peer workbenches to a native DAK process/package service only after scheduler, syscall, filesystem and kernel capability enforcement exist.

Peer applications and host tools remain user-space programs. None is a kernel module or an executable that the Stage 1 kernel can start.

## Kernel Runtime — x86-64 GDT/TSS/IST bootstrap

- [x] Owned seven-entry GDT with kernel/user code and data descriptors plus a 64-bit available-TSS descriptor.
- [x] One bootstrap CPU TSS with RSP0 and dedicated IST1 double-fault, IST2 NMI and IST3 page-fault stacks.
- [x] IDT exception gates select the dedicated IST stacks; host tests verify descriptor layout and vector-to-IST routing.
- [x] Boot installs GDT/TSS before the exception IDT; BIOS/UEFI build remains independently gated.
- [ ] Per-CPU GDT/TSS allocation and AP startup are not implemented.
- [ ] Ring 3 entry/return, syscall stack switching, external interrupts, PIC/APIC/IOAPIC routing and timer scheduling remain pending.
- [ ] Exception handlers remain fatal diagnostics; dedicated stacks do not yet provide recovery.

## Project identity and quality policy — 2026-12-02

- [x] Added the Reaper reference policy `DAK/system/project_quality.rpr` and conformance assertions to `contract_tests.rpr`: six independent axes, twenty synonyms per axis, explicit product scope/exclusions, consent and uncertainty, bounded formula checks, evidence-required claims and recognition provenance.
- [ ] Native kernel enforcement is not implemented; the policy remains a Reaper reference contract and must not be described as a privileged kernel capability.

## Newly specified contracts — 2026-11-25

- [x] DAK interaction and application ergonomics standard: normative requirements for motor/visual/cognitive interaction, keyboard, focus, accessibility, windowing, errors, recovery, privacy and usability evidence. This is a specification, not proof that native desktop services meet it.
- [x] BAV Security Bundle v1 JSON contract and schema: the .bav namespace is reserved for signed declarative antivirus policy bundles; signature verification, scanner execution, quarantine and enforcement are not implemented by the schema.
- [x] .bav / .bufspec namespace collision recorded for separate Reaper registry migration; no extension parser support is claimed.
- [x] Reaper Beelzebul 66-rule repository scanner and defense-context TSV inspected as separate specialist inputs; neither is represented as DAK endpoint protection.
- [ ] Re-verify the Java context-classifier source/test paths named in Reaper documentation before claiming that classifier is implemented or using it as a shipped DAK dependency.

## Mora host-native shell — 2026-11-25

- [x] Added a Qt 6 Widgets desktop executable as a host-native Mora surface; its windows are real top-level host windows, not HTML elements or WebView content.
- [x] Reused `mora/apps.json` for built-in apps and ecosystem workbench discovery; the native launcher does not execute manifest command strings.
- [x] Added local Poi draft persistence through `QSettings` and a user-selected, read-only folder listing in Abriganza.
- [x] Added an explicitly visual-only VentuSample waveform panel that states audio playback and DSP integration are unavailable.
- [x] Added a CMake target, headless native-window/navigation smoke test and dedicated Qt 6 CI workflow.
- [ ] Obtain a passing Qt 6 build and smoke-test run before marking the host-native shell build gate verified.
- [ ] Launch Mora inside a DAK user session after the process model, syscall ABI, filesystem, service supervisor, native input path and compositor exist.

The Qt application is native to the host OS. It is not a kernel-owned DAK compositor, window manager, system service or process launcher. The bootable Stage 1 image still halts before a user session.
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
- [x] Imperial Noir & Glass semantic palette, reduced-motion policy and frame-budget classification.
- [x] Reaper contract suite for tree-walk and VM execution, wired into GitHub Actions.

## Partial or external boundaries

- [x] x86_64 CPU exception IDT: vectors 0–31 have interrupt-gate descriptors, normalized assembly stubs and a fatal serial/framebuffer diagnostic path. Host tests validate descriptor fields and the C/assembly frame offsets; BIOS/UEFI QEMU now verifies the post-`lidt` marker. This does not enable maskable interrupts.
- [ ] Owned GDT, TSS and dedicated IST stacks for double fault/NMI; the current handlers still use the active boot stack.
- [ ] PIC/APIC setup, IRQ remapping, timer/keyboard routing and interrupt-safe scheduling.

- [x] Experimental x86_64 Stage 1 boot image (QEMU BIOS/UEFI verification passed): pinned Limine v12.11.1; DAK-owned freestanding entry; Boot Info v1 handoff validation; BIOS and UEFI QEMU boot gates; native monotonic 4 KiB physical-frame allocator over validated USABLE regions. The kernel allocates and clears one frame through HHDM and emits `DAK_BOOT_OK stage=1`. CI run 45527148367 passed host CTests, freestanding ISO build, BIOS and UEFI QEMU boots; both serial logs report `DAK_BOOT_OK stage=1`. This is not yet a running process/service OS session.
- [x] Host-tested frame allocator contract: alignment, reserved-range exclusion, minimum address, malformed/overlapping/overflowing map rejection and exhaustion.
- [ ] Reusable frame allocator/free path, page tables, MMIO and DMA.
- [ ] Actual preemptive scheduler, work stealing, fibers and OS-thread runtime.
- [ ] Shared-memory zero-copy IPC, wakeups and cancellation.
- [ ] PCI/PCIe/USB/ACPI enumeration and driver package parsing.
- [ ] Cryptographic driver signature verification and isolated driver loading.
- [ ] Sensor collection, hardware telemetry and DPC/ISR tracing.
- [ ] BLAKE3 hashing, persistent semantic graph, structural sharing and general CRDT synchronization.
- [ ] GPU command submission and accelerated compositor.
- [ ] Freestanding native Reaper compiler/backend and self-hosted compiler.
- [ ] Production boot chain and usable kernel remain incomplete: no reusable memory manager, interrupts, process model, syscall layer, driver runtime, filesystem, service supervisor or compositor is present.
- [ ] Process model, syscall ABI and kernel-enforced capabilities.
- [ ] Package manager, init process tree, filesystem and installer.
- [ ] Audio engine, Wayland-compatible compositor and native settings applications.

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


## DAKBridge runtime orchestration — 2026-11-23

- [x] PE inspection reuses the shared PE32/PE32+ parser, including section and import metadata.
- [x] ELF header inspection reports architecture, bitness and endianness.
- [x] Read-only runtime discovery for Wine, Proton, CrossOver, Bottles, Box64 and supported QEMU user-mode tools.
- [x] Purpose-aware backend selection and structured argv/environment planning for supported targets.
- [x] Versioned JSON plan schema and synthetic-file/runtime-stub test coverage.
- [ ] Native target process creation, compatibility-prefix management for third-party runtimes, sandbox enforcement and graphics/audio translation.

The runtime inventory and plan generator do not invoke a discovered runtime or target. Both execution_started and prefix_created are false in the versioned plan.


## Release packaging and deployment planning — 2026-11-23

- [x] Deterministic release component-bundle packaging from a validated system manifest.
- [x] Component files are copied and re-hashed during packaging to detect changes in the source tree.
- [x] SHA-256 inventory for release metadata and component payloads.
- [x] Optional Ed25519 signing of release metadata with OpenSSL.
- [x] Archive verifier for canonical paths, unsupported links, duplicate files, expanded-size limits, manifest digest, component hashes and checksum inventory.
- [x] Optional Ed25519 signature verification against an externally supplied public key.
- [x] Non-destructive GPT deployment layout planner with EFI, two system slots, recovery and user data.
- [x] USB, PXE, UEFI HTTP Boot/iPXE and cloud deployment plan targets.
- [x] CLI entry points: `build-release`, `verify-release` and `deployment-plan`.
- [x] JSON schemas for release metadata and deployment plans.
- [ ] Production installer and hybrid USB deployment. The experimental ISO pipeline is documented separately in [BOOTABLE_IMAGE.md](BOOTABLE_IMAGE.md); it does not imply a disk installer or supported hardware matrix.
- [ ] PXE/HTTP boot server provisioning, DHCP/TFTP configuration, native boot handoff and boot-chain signature enforcement.
- [ ] Physical disk installer and safe destructive-write workflow.
- [ ] Native A/B slot selection, boot-success confirmation and automatic rollback.
- [ ] Cloud disk-image conversion and validation.
- [ ] Firmware, VM and hardware boot qualification.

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

These are partial browser-shell features. The new DAK package catalog remains at design maturity and does not indicate that the corresponding native services ship in an OS image.


## DAK Desktop optimizer — 2026-11-23

- [x] Read-only Desktop/Рабочий стол inventory, item count and temporary-name hints.
- [x] Ten-item default clutter threshold and machine-readable audit report.
- [x] Explicitly confirmed move-to-Inbox operation for regular files, with collision-safe names and no deletion.
- [x] Current-user startup-folder inventory and reversible disable/restore on Windows and Linux.
- [x] Windows HKCU Run inventory and backup-before-disable / restore behavior.
- [x] Bounded process and memory snapshot; optional psutil enrichment.
- [x] Native Tk user-space maintenance window and `DAK desktop` CLI.
- [x] Reaper desktop policy contract for allowed actions and clutter threshold.
- [ ] Production DAK compositor, native window manager, true virtual workspaces and shell integration.
- [ ] Native process manager, tray/notification services, capability broker and kernel-enforced resource scheduling.
- [ ] MacOS LaunchAgents integration and machine-wide/service startup management (intentionally outside this module's scope).

The native Tk tool is a user-space utility. It is not a compositor, a boot-time shell, a kernel service or proof of a bootable DAK image. The Mora panel only links to the native command; it does not access host resources from browser JavaScript. See [DAK Desktop optimization](DESKTOP_OPTIMIZATION.md).


## Unified capability completeness gate — 2026-11-23

The shared [Engineering Evolution and Capability Completeness Standard](ENGINEERING_EVOLUTION_FRAMEWORK.md) applies to every Mora and DAK capability. A feature is complete only for its explicitly declared scope and only when source, tests, CI and documentation agree.

- Mora now has a Qt 6 Widgets host-native adapter and retains the browser preview separately; neither is a kernel-owned desktop session. The Reaper native bridge is a policy-only event envelope pending freestanding runtime, DABI64/IPC transport and kernel service integration.
- User-space maintenance utilities are not kernel services, a compositor, a bootloader, a driver manager or proof of a bootable operating-system image.
- Catalogued applications and proposed DAK services remain specifications until executable implementations and integration tests exist.
- Kernel, boot, process, filesystem, compositor, driver and capability-enforcement work stays partial or planned until the relevant native code and target-platform tests are present.
- Each release review must trace requirement → design → source → tests → CI → documentation → versioned contract and retain rollback or recovery evidence for risky changes.

The existing implemented/partial boundary list above remains authoritative. This standard does not promote any partial or planned subsystem automatically.



## DAK Desktop policy core — 2026-11-25

- [x] Deterministic Reaper window records, geometry bounds, modal-focus rules, reserved z-order layers, resize policy and bounded tile metrics.
- [x] Taskbar entry validation, system-process hiding, pinned/running visibility, per-app window grouping and workspace-aware activation decisions.
- [x] Desktop session lifecycle, workspace-switch authorization and snapshot restore admission policy.
- [x] Notification admission, anti-spoofing, system-priority separation, expiry and bounded queue/backpressure rules.
- [x] App sandbox admission policy with catalog/signature evidence gates, capability-subset checks, network broker requirement and explicit permission approval boundary.
- [x] Replaced the earlier flat palette tokens with the Imperial Noir & Glass semantic palette and status roles; reduced-motion behavior remains policy-controlled.
- [x] Reaper contract tests added to the existing tree-walk and VM CI suite.
- [ ] Native DABI64/IPC host adapter, trusted capability broker and process-backed window lifecycle.
- [ ] Boot-time desktop session, compositor, input dispatch, notification service, persistent profiles and real Jora launch adapter.
- [ ] Software framebuffer presentation and GPU compositor, hotplug recovery, accessibility bridge and target-hardware qualification.

The new policy core is executable through the Reaper reference runtime, but it is not yet a native desktop session. Signature/catalog verification booleans must be produced by independent native verifiers; policy functions do not perform cryptography or enforce address-space isolation. Stage 1 still halts before process and service startup. See the Reaper-first desktop policy architecture document.

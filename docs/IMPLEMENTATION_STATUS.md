# Mora + Lanthem unified shell — 2027-01-01

- [x] Consolidate the 15 desktop directions into one Mora profile contract, with named layout/task profiles rather than parallel desktop shells.
- [x] Define Mora as the DAK desktop/session shell and Lanthem as the DAK Anthem phone/tablet/foldable shell.
- [x] Add the canonical `design-system/mora-lanthem.v1.json` contract and JSON Schema, including shared semantic/accessibility/truth states and explicit platform boundaries.
- [x] Document Mora Everyday desktop layout, workspaces, windows, command deck, Orbit rail, dock, responsive rules and acceptance criteria.
- [x] Document Lanthem phone/tablet/foldable layouts, Today surface, launcher, quick controls, notification shade, multitasking, accessibility and mobile platform gates.
- [x] Set the PWA title/manifest and Android launcher label to Lanthem while retaining DAK Anthem as the mobile OS product identity.
- [x] Add the Lanthem theme adapter and an app-scope token copy so installed PWA assets can be cached offline without importing a sibling path.
- [x] Add a Reaper-backed shell contract test covering product identity, 15 Mora profiles, mobile layouts, token parity and preview boundaries.
- [x] Align visible Mora/BLACKLINE labels and public native-session switches with DAK; rename the native-session enum source identifier without changing its numeric value.
- [ ] Run the repository Reaper/Node shell test workflow on this branch.
- [ ] Run Qt 6 / C++20 native Mora configure, build, offscreen smoke and CTest.
- [ ] Run Android Gradle unit/build checks and phone/tablet emulator plus physical-device smoke.
- [ ] Qualify kernel-owned Mora compositor/session and the DAK Anthem device image separately; neither is certified by a host shell or PWA/companion build.

**Maturity:** architecture, versioned design contract, PWA/Android companion identity and source-level conformance tests are present on the feature branch. The native Qt shell, PWA, Android companion, kernel session and mobile OS image retain separate verification lanes. No result is promoted to `verified` or `release-verified` until the corresponding build/test/device evidence is attached.

---

## DAK Anthem mobile OS — product baseline · 2027-01-01

**Identity:** DAK Anthem is a complete, standalone mobile operating system for smartphones, tablets, foldables and other mobile device classes. It is not an audio player or media product.

**Current evidence boundary:** this entry records the product definition and architecture direction only. It does not certify a bootable Anthem image, released phone/tablet build, working modem/radio stack, qualified drivers or universal device compatibility. The current DAK implementation status below remains scoped to the implementation and test evidence named by each entry.

**Initial mobile UI surfaces:** `src/web-surfaces/mobile-dak-index.rpr` (home/app surface), `mobile-dak-blackline.rpr` (Control Center) and `mobile-dak-downloads.rpr` (device setup/update center) are semantic native-UI scene definitions. They are not proof of a running mobile OS.

See [DAK Anthem Mobile OS v1](DAK_ANTHEM_MOBILE_OS_V1.md) for architecture, device-profile rules, security invariants and roadmap.

---

## Mora first-party native apps v1 — 2026-12-30

- [x] Replace the generic native catalogue fallback for Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify with seven dedicated Qt surfaces.
- [x] Add local image browsing, preview/favourites and non-destructive preview rotation to Kavun.
- [x] Add a locally persisted income/expense ledger, monthly budget totals and recurring-subscription notes to Ka-bon.
- [x] Add local Gloverty scenario authoring, validation and deletion; keep scenarios unarmed until the DAK event/action provider exists.
- [x] Add manual compass bearing and coordinate-to-coordinate initial azimuth/distance calculation to Po.
- [x] Add a user-managed native executable library to Illidia; launch requires a user confirmation and a Reaper games / launch-local-game decision.
- [x] Add mounted-volume inventory and a separate manually maintained device register to Unify.
- [x] Add read-only audio input/output enumeration to Cockos when Qt Multimedia is available; report the unavailable-provider state otherwise.
- [x] Add atomic, versioned local JSON stores and an offscreen smoke test for all seven surfaces.
- [x] Extend Reaper's session contract and tests to reject unconfirmed, out-of-scope and unknown game-launch commands.
- [ ] Record strict Qt CMake build, CTest, and platform packaging results on this branch.
- [ ] Connect the existing Kavun C11 search contract to sanitized preview preparation, async HTTPS transport, credential vault and remote thumbnail hardening.
- [ ] Connect Gloverty to the real DAK event scheduler, gesture inputs and capability-bound action dispatcher.
- [ ] Add Po's permission-scoped location/magnetometer providers.
- [ ] Add Illidia's verified Wine/Proton/DuckBridge and game-store adapters.
- [ ] Add Unify's PCI/USB/Bluetooth discovery and driver lifecycle through the DAK device provider.
- [ ] Add platform system-audio routing/control for Cockos without moving creative audio work out of VentuSample.

**Maturity:** native local-first v1 surfaces are implemented in source. Hardware, network, payment, game-compatibility and automation providers remain explicit integration gates; no synthetic provider data is shown. See [Mora seven native apps v1](MORA_SEVEN_NATIVE_APPS_V1.md).

# DAK implementation status

## VM Memory v1 — 2026-12-28

- [x] Add a bounded C11 virtual-region registry with private/shared/guard regions and W^X admission.
- [x] Add demand-fault page allocation, zero-fill and explicit OOM/provider error handling.
- [x] Add physical-frame reference accounting, private COW clone, copy-on-write write faults and last-owner promotion.
- [x] Add x86-64 adapter for the owned frame allocator, HHDM and page-table map/protect/unmap/replace operations; fail closed without NX.
- [x] Register the module in CMake and the freestanding Stage 1 object link.
- [x] Add host CTest for demand allocation, COW, shared mappings, OOM, rejection and cleanup.
- [ ] Confirm strict CMake/CTest and sanitizer runs on the exact feature branch.
- [ ] Route vector 14 to the per-process VM space and add BIOS/UEFI QEMU demand/COW/OOM fault-injection evidence.
- [ ] Add SMP TLB shootdown, per-CPU ownership and interrupt-safe scheduler integration.

**Maturity:** source, host contract tests and a BSP page-table adapter are submitted in PR review. The active PID 1 loader still eagerly maps its ELF image; the page-fault resolver is not yet called by the live exception path. This is not yet a claim of booted demand paging or complete process fork.

See [DAK Helix Kernel Foundation v1](DAK_HELIX_KERNEL_V1.md) for the architecture, implemented boundaries and verification commands.

## DAK Service Recovery Guard v1 — 2026-12-22

- [x] Added deterministic Reaper policy for capped exponential backoff, bounded retries, fixed-duration failure windows and explicit quarantine.
- [x] Added a host-testable C11 counterpart and CTest regression target, including malformed-state and monotonic-time rejection.
- [x] Added Reaper reference-runtime and VM workflow checks.
- [ ] Integrate the C policy into the live DAK service supervisor and application lifecycle broker.
- [ ] Qualify trusted timer delivery, durable recovery state, process-generation handling and reboot recovery.

**Maturity:** source and regression coverage added in the feature branch; CI execution is pending. This is not yet a live native process supervisor.

The layout validator checks repository structure and ownership metadata only. It does not prove a kernel capability, compile source, boot an image or replace QEMU/native tests.

- [x] Added a freestanding C11 MORA renderer under `kernel/graphics`; no Qt, WebView, browser engine, heap allocation or host GUI API is used by the renderer.
- [x] Added a bounded ARGB8888 render contract with 640×480 minimum, 1280×720 maximum, 2048-pixel stride cap, explicit capacity validation, address-overflow checks and untouched row padding.
- [x] Added a warm linen/espresso desktop composition: persistent top bar, navigation rail, central workspace, compact Orbit context panel and dock; centered on wider scanout modes.
- [x] Wired the renderer into the Stage 1 framebuffer surface initialized by the boot-console integration branch. The existing text console remains available as a framebuffer fallback for smaller modes and as a serial diagnostic fallback.
- [x] Added the renderer to the freestanding ISO object graph and the root CMake/CTest graph.
- [x] Added host contract tests for full/compact layouts, palette output, stride padding, invalid geometry, short buffers and failure atomicity.
- [ ] Confirm the new renderer and updated BIOS/UEFI Stage 1 image pass strict-C, CMake/CTest and QEMU CI on this branch before calling the slice verified.
- [ ] Continue from boot presentation to owned page-backed surfaces, user address spaces, process generations, DABI64 window/surface capabilities, input routing, scheduler-driven presentation and a real user-mode MORA session.

**Maturity:** native kernel-rendered MORA boot scene. This does not yet provide an interactive desktop, process-backed windows, pointer/keyboard input, application launch, user workspaces, GPU acceleration or a persistent user session. Stage 1 still halts after boot diagnostics.

## DAK Gaming Experience 133 — 2026-12-05

- [x] Added the exactly numbered 133-function gaming catalogue, architecture boundaries, maturity tags and phased acceptance plan in [DAK Gaming Experience 133](DAK_GAMING_EXPERIENCE_133.md).
- [x] Added the DAK gaming-profile v1 JSON Schema and a safe default profile; telemetry and overlay are disabled and provider-driven system effects are schema-forbidden.
- [x] Added pure Reaper contracts for profile bounds, FPS/frame-time, telemetry provenance, thermal recommendations, background-work admission, compatibility disclosure, controller/audio/capture profiles, update admission and bounded recovery.
- [x] Added Reaper policy tests for the tree-walk and VM CI lanes plus a Python test for the 133-item catalogue and profile schema.
- [x] Added a native MORA Gaming Center panel behind the Mora Boost entry. It saves current-user preferences only and explicitly reports that hardware/kernel effects are unavailable.
- [ ] Confirm the new gaming policy/schema workflow and native Qt build/smoke tests pass on this branch before merge.
- [ ] Implement the missing DAK process/session, graphics, input, audio, package, update, verified-boot and recovery providers before promoting their GATE items.

**Maturity:** P0 contracts and a bounded host-native preference surface are submitted for validation. This is not a 133-function native gaming OS release; all system effects remain gated by their real providers.

## Reaper Mesh Sync Protocol v1 — 2026-12-05

- [x] Added the DAK-owned RMSP v1 specification for authenticated Desktop/Mobile session synchronization over QUIC/TLS.
- [x] Added a strict decoded-frame JSON Schema for HELLO, STATE_DIGEST, DeltaBatch, ACK/NACK and snapshot/control payloads; deterministic CBOR remains the specified wire representation.
- [x] Added a Reaper policy mirror for generation-bound vector-clock causality, frame/batch validation, operation-version checks, sequence repair, durable-ACK eligibility, concurrent scalar conflict selection, idempotent PN-Counter component merge, mobile outbox decisions and immutable snapshot seals.
- [x] Added an RMSP federation adapter that composes Tier 13 `global_hive.rpr` peer admission rather than duplicating trust, freshness, consent, resource and capability policy; adapter tests cover those gates and authenticated replica binding.
- [x] Added focused Reaper policy and JSON Schema conformance cases.
- [ ] Execute and verify RMSP core, RMSP federation adapter and reused Global Hive policy cases with both Reaper tree-walk and VM engines in CI; source addition is not test evidence.
- [ ] Select and qualify the production QUIC v1/TLS 1.3 provider and authenticated DAK device-identity/key provider.
- [ ] Connect the service to the DAK network path, capability broker, authenticated IPC and service supervisor.
- [ ] Implement crash-safe desktop/mobile operation journals, atomic state commits, BLAKE3/canonical-CBOR codecs and type-specific CRDTs.
- [ ] Verify reconnect/path migration, packet loss, duplicate/replay, sequence gaps, malformed payloads, power loss, low-battery scheduling, quota/backpressure and multi-device conflict cases.

**Maturity:** SPECIFIED ONLY. The DAK network stack and native service lifecycle are not complete; no running QUIC/mesh service or production Desktop ↔ Mobile replication is claimed.


Updated: 2026-11-25

## Nobara-informed Mora experience — 2026-11-25

- [x] Added a versioned DAK-owned experience profile contract for workstation, creator, living-room and handheld presentation preferences.
- [x] SetupUP stores an explicitly approved Mora host-shell profile in current-user QSettings; it does not change OS power, kernel, display or device settings.
- [x] Sestem exposes the intended staged update order while explicitly reporting that the native updater, package manager and rollback service are not connected.
- [x] Unify exposes the current device-service boundary; live PCI/USB enumeration and driver installation/update remain unavailable.
- [x] Mora Boost stores a local gaming preference only; no process, TDP, clock, voltage, driver, controller or GPU telemetry operation is performed.
- [x] Added Reaper reference contracts for host-profile scope, staged update sequencing/rollback preconditions and software-source admission.
- [ ] Native package repository, signed package manager, image updater, transactional rollback and installer remain planned.
- [ ] Native hardware enumeration, driver verification/loading, Gamescope session, controller routing and graphics/audio services remain planned.

These features are inspired by general Nobara experience patterns and are implemented independently in Mora/Reaper. Reaper contract success proves reference-policy behavior only; the Stage 1 kernel still halts before a user session.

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
- [ ] Launch Mora inside a Dak user session after the process model, syscall ABI, filesystem, process bootstrap record, native input path and compositor exist.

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

## Implemented host-side executable runtime

- [x] Bounded PE/DOS/ELF/Mach-O header inspection and architecture classification.
- [x] Private imported application store with ZIP path/size limits, per-file SHA-256 manifests and pre-launch integrity verification.
- [x] Windows host PE process creation, plus installed Wine and DOSBox adapter discovery on POSIX hosts.
- [x] Direct argv-based process creation with shell disabled, explicit launch approval, PID tracking and process termination.
- [x] Optional Linux bubblewrap filesystem/network namespace isolation for Wine/DOSBox; unisolated host launches require explicit approval.
- [x] QEMU guest disk registration with SHA-256 verification, snapshot-by-default boot and networking disabled by default.
- [x] Optional user-supplied DXVK archive installation into managed Wine prefixes with expected archive digest and installed-file verification.
- [x] Authenticated loopback API used by Mora Bridge; Windows CI executes a real PE host process.

These are host-side integrations. They do not provide kernel-level process isolation or prove that the DAK image boots.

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


## Native kernel capability authority — 2026-12-02

- [x] Added the bounded C11 Capability Ledger v1 under kernel/core: typed object generations, process-principal generations, fixed slot/reservation tables, epoch-bound handles and optional IRQ-save critical-section hooks.
- [x] Added strict delegation attenuation with escrowed byte/operation quotas; delegation itself consumes one parent operation.
- [x] Added exact-sequence admission, range checks, transactional reserve/commit/abort, generation-safe slot reuse, descendant revocation, expiry reaping and global epoch invalidation.
- [x] Added a standalone kernel/core CMake project and native contract tests, including sanitizer execution in a dedicated workflow.
- [x] Added the Reaper reference-policy module and included its invariants in kernel_integrity_tests.rpr.
- [x] Published the full kernel architecture and capability trust-boundary documentation.
- [ ] Capability Ledger is not yet connected to the active Limine Stage 1 boot journal, process table, DABI64 syscall dispatch, scheduler or device/IRQ/DMA callsites.
- [ ] Ring-3 isolation, AP startup, preemptive SMP scheduling, full virtual memory, VFS, network stack and native device drivers remain unimplemented.

The ledger is a kernel-core authority mechanism, not a cryptographic token system. Raw slot/generation/epoch handles must remain kernel-internal until a process-owned DABI64 handle table is implemented. Reaper policy checks do not prove native hardware enforcement. Stage 1 boot evidence remains separate from these host-side contract tests.


## Duck NVMe Controller Bring-up Contract v1 — 2026-12-26

- [x] Added a strict C11, injectable NVMe controller register contract under `kernel/drivers/nvme/`.
- [x] Decoded `CAP`/`VS`, retained the full 32-bit `MQES + 1` range, and validated NVM command-set support, queue sizes, page-size exponent, DMA address width, alignment, overflow and queue overlap.
- [x] Added legacy `CAP.TO` handling and NVMe 2.x `CAP.CRMS`/`CRTO.CRWMT` ready-with-media handling. Controllers without the required ready-with-media mode fail closed.
- [x] Added admin queue register programming, bounded ready polling, controller-fatal handling and `DSTRD`-aware doorbell offset bounds.
- [x] Added register-model tests, strict compiler warnings and AddressSanitizer/UndefinedBehaviorSanitizer test commands; registered the contract in the root CMake/CTest graph.
- [ ] Bind the contract to a discovered PCI NVMe function and a real BAR mapping backend.
- [ ] Connect the existing DMA/IOMMU and interrupt resource managers; allocate and pin verified DMA queue buffers.
- [ ] Implement Admin command submission/completion, Identify Controller/Namespace, namespace lifecycle and I/O queues.
- [ ] Implement PRP/SGL data transfers, timeout/abort/recovery handling and a block-device/VFS adapter.
- [ ] Verify with QEMU NVMe emulation, fault injection and physical NVMe hardware before promoting beyond host-tested maturity.

**Maturity:** host-tested controller-register contract only. The new code does not perform SSD discovery or block I/O and does not qualify any physical NVMe device.


## Duck Deployment Center and initramfs read primitive — 2026-12-30

- [x] Add a native Qt 6 Duck Deployment Center module inside the existing DAK System composition root, with glass surfaces, one-shot firmware selection and read-only package metadata.
- [x] Reuse the existing Live installer; do not add a second partition/write implementation.
- [x] Add the freestanding C11 initramfs_read_file API for copying one unambiguous regular file from a fully validated newc archive into a caller-owned buffer.
- [x] Reject traversal, duplicate archive names, directory/symlink entries and insufficient buffers without partial writes.
- [x] Add focused CTest targets for the deployment model and initramfs file reader.
- [ ] Run and pass strict CMake/CTest, native Mora desktop smoke tests, BIOS/UEFI QEMU checks and disposable Linux UEFI BootNext qualification.

**Maturity:** host-native deployment panel and bounded initramfs archive read primitive. The Stage 1 boot path still does not unpack/mount the archive, execute /init as PID 1 or start a kernel-owned Mora session. The package catalog remains inspection-only; signed packages and durable target-root installation transactions remain future work.

# DuckOS implementation status

## Bounded system event journal v1 — 2026-12-02

- [x] Added caller-owned C11 event storage, stable sequence assignment, timestamp-order validation, bounded severity/message validation and dropped-record accounting.
- [x] Added an independent native CMake target, compatibility aggregate link and CTest contract suite.
- [ ] Stage 1 boot, exception, allocator, scheduler and host desktop event producers are not connected. No persistence, interrupt-safety or per-CPU merge guarantee is claimed.

Updated: 2026-12-02

## Build verification workflow — 2026-12-02

- [x] Updated the optional host desktop configuration to use `find_package(Qt6 COMPONENTS Widgets QUIET)`, explicit DAK `STATUS` messages, and target-gated desktop smoke-test registration.
- [x] Added `.github/workflows/dak-verify.yml` with tracked JSON syntax validation, Reaper source checks and tree-walk/VM suites, README localization parity, deterministic Qt-absent configuration, Qt 6 desktop build/CTest, and the repository's real BIOS/UEFI QEMU boot scripts.
- [x] Clarified in all four README languages that Qt 6 Widgets is optional and that the native desktop target is omitted when the component is unavailable.
- [ ] First execution of the new workflow is pending; no CI result is claimed until GitHub Actions reports it.

## Build verification workflow — 2026-12-02

- [x] Updated the optional host desktop configuration to use `find_package(Qt6 COMPONENTS Widgets QUIET)`, explicit DAK `STATUS` messages, and target-gated desktop smoke-test registration.
- [x] Added `.github/workflows/dak-verify.yml` with tracked JSON syntax validation, Reaper source checks and tree-walk/VM suites, README localization parity, deterministic Qt-absent configuration, Qt 6 desktop build/CTest, and the repository's BIOS/UEFI QEMU boot scripts.
- [x] Clarified in all four README languages that Qt 6 Widgets is optional and that the native desktop target is omitted when the component is unavailable.
- [ ] First execution of the new workflow is pending; no CI result is claimed until GitHub Actions reports it.

## Unified Stage 1 build and boot-state evidence — 2026-12-02

- [x] Moved the freestanding x86-64 Stage 1 ELF into the root CMake build graph with the existing linker script and assembly entry/exception sources.
- [x] Made Ninja the canonical generator for native contract and boot-image CI; added `CMakePresets.json` and the `scripts/run_dak_ci.sh` local verification entry point.
- [x] Removed the parallel hand-written GCC compile/link sequence from `boot/build-iso.sh`; it now packages the CMake-produced ELF or invokes the same CMake target when used standalone.
- [x] Added `DAK_KERNEL_READY stage=1` and a bounded `DAK_STATE_V1` serial accounting event after Boot Info validation and early-frame initialization. The prior `DUCKOS_BOOT_OK` marker remains for existing consumers.
- [x] BIOS and UEFI QEMU verification for the versioned readiness/state events passed in GitHub Actions run [46846048821](https://github.com/Ivan-VHS/DAK/actions/runs/46846048821): both modes emitted `DAK_KERNEL_READY` and a complete `DAK_STATE_V1` record.
- [ ] Desktop IPC/shared-memory transport, process model, page-table service, scheduler and monotonic clock remain unimplemented. The current serial event is one-way Stage 1 observability, not a desktop bridge.
- [ ] Pytyliki native diagnostic adapter, Kaskad resource-ID display codec and release signature verification remain gated by explicit ABI, conformance and key-management contracts.

## Gaming system policy v1 — 2026-12-02

- [x] Added Reaper primary-kernel admission policy requiring x86_64, DABI64-v1, freestanding ring-0 execution, qualified native Reaper code generation and disabled hosted fallback.
- [x] Added immutable verification-model lifecycle with revision/digest/epoch snapshots; frozen/installing states reject mutation and installed snapshots are revised by creating a new draft.
- [x] Added condition predictors bound to ruleset revision, install epoch and expiry; predictions cannot bypass fresh authoritative commit checks.
- [x] Added an exact-set install barrier that rejects missing/duplicate operations and routes failed operations to recovery.
- [x] Added unified application code-byte, page-aligned memory and bounded disk-sector contracts, including shared ruleset identity and non-overlap checks.
- [x] Added regression assertions to `system_platform_tests.rpr`; the existing workflow checks DuckOS Reaper sources and runs tree-walk and VM contract suites.
- [ ] Native Reaper freestanding code generation, atomic protected verification locks, actual predictor source revalidation, durable install transactions, physical page mapping and block-device writes remain pending.
- [ ] The new policy layer is not yet wired into the Limine Stage 1 boot entry or a production installer; Stage 1's existing boot behavior remains unchanged.

The primary-kernel admission contract intentionally rejects the current repository profile while `native_freestanding_codegen` remains `not-yet-qualified`. Contract completion is not native kernel completion. See [Native kernel integrity contracts v1](NATIVE_KERNEL_CORE_V1.md).


Updated: 2026-11-25

## Nobara-informed Mora experience — 2026-11-25

- [x] Added a versioned Duck-owned experience profile contract for workstation, creator, living-room and handheld presentation preferences.
- [x] SetupUP stores an explicitly approved Mora host-shell profile in current-user QSettings; it does not change OS power, kernel, display or device settings.
- [x] Sestem exposes the intended staged update order while explicitly reporting that the native updater, package manager and rollback service are not connected.
- [x] Unify exposes the current device-service boundary; live PCI/USB enumeration and driver installation/update remain unavailable.
- [x] Mora Boost stores a local gaming preference only; no process, TDP, clock, voltage, driver, controller or GPU telemetry operation is performed.
- [x] Added Reaper reference contracts for host-profile scope, staged update sequencing/rollback preconditions and software-source admission.
- [ ] Native package repository, signed package manager, image updater, transactional rollback and installer remain planned.
- [ ] Native hardware enumeration, driver verification/loading, Gamescope session, controller routing and graphics/audio services remain planned.

These features are inspired by general Nobara experience patterns and are implemented independently in Mora/Reaper. Reaper contract success proves reference-policy behavior only; the Stage 1 kernel still halts before a user session.

## Ecosystem source and interface integration — 2026-11-25

- [x] DuckOS pins Reaper, Pytyliki, OPlague and VentuSample as four independent Git submodules with exact commits and preserved upstream licenses.
- [x] Release ISO pipeline builds/tests the four host workbenches and packages source, notices and checksums; host binaries are not kernel executables.
- [x] Reaper consumes Pytyliki C ABI v1 through an explicit absolute library path and checks ABI version before calls.
- [x] Reaper validates OPlague device snapshot v1, GPU telemetry v1 and DuckOS hardware inventory v1 for read-only audit workflows.
- [x] Machine-readable integration graph and Node tests verify source pins, licenses, interface artifacts and maturity labels.
- [x] Reaper exposes OPlague GPU telemetry v1 validation and normalization through read-only reference-runtime builtins; unknown sensor values remain unknown.
- [x] Reaper consumes VentuSample pack-v1 metadata, validates exact cardinality and safe file names, derives 22 normalized descriptors and compares manifests deterministically.
- [x] Federation graph records both Reaper consumers as implemented interoperability, backed by source, schema and tests.
- [ ] Implement trusted native DuckOS JSON ingestion for the policy bridge and verify publisher/build provenance; SHA-256 alone is not a signature.
- [ ] Connect peer workbenches to a native DuckOS process/package service only after scheduler, syscall, filesystem and kernel capability enforcement exist.

Peer applications and host tools remain user-space programs. None is a kernel module or an executable that the Stage 1 kernel can start.

## Kernel Runtime — x86-64 GDT/TSS/IST bootstrap

- [x] Owned seven-entry GDT with kernel/user code and data descriptors plus a 64-bit available-TSS descriptor.
- [x] One bootstrap CPU TSS with RSP0 and dedicated IST1 double-fault, IST2 NMI and IST3 page-fault stacks.
- [x] IDT exception gates select the dedicated IST stacks; host tests verify descriptor layout and vector-to-IST routing.
- [x] Boot installs GDT/TSS before the exception IDT; BIOS/UEFI build remains independently gated.
- [ ] Per-CPU GDT/TSS allocation and AP startup are not implemented.
- [ ] Ring 3 entry/return, syscall stack switching, external interrupts, PIC/APIC/IOAPIC routing and timer scheduling remain pending.
- [ ] Exception handlers remain fatal diagnostics; dedicated stacks do not yet provide recovery.

## Newly specified contracts — 2026-11-25

- [x] DuckOS interaction and application ergonomics standard: normative requirements for motor/visual/cognitive interaction, keyboard, focus, accessibility, windowing, errors, recovery, privacy and usability evidence. This is a specification, not proof that native desktop services meet it.
- [x] BAV Security Bundle v1 JSON contract and schema: the .bav namespace is reserved for signed declarative antivirus policy bundles; signature verification, scanner execution, quarantine and enforcement are not implemented by the schema.
- [x] .bav / .bufspec namespace collision recorded for separate Reaper registry migration; no extension parser support is claimed.
- [x] Reaper Beelzebul 66-rule repository scanner and defense-context TSV inspected as separate specialist inputs; neither is represented as DuckOS endpoint protection.
- [ ] Re-verify the Java context-classifier source/test paths named in Reaper documentation before claiming that classifier is implemented or using it as a shipped DuckOS dependency.

## Reaper-VHS GPU protocol — 2026-11-25

- [x] Reaper GPU ABI and explicit per-process GPU context/capability contract.
- [x] Four-tier GPU memory admission: physical VRAM, raw host RAM, compressed host RAM and swap; virtual commitment remains bounded by declared backing.
- [x] VHS Codec v1 lossless zero/constant/RLE/raw policy with a 4096-byte block limit and trusted SHA-256 handoff.
- [x] Same-security-domain deduplication with exact-byte confirmation, immutable-page restriction, reference counts and copy-on-write decisions.
- [x] HyperSwap cold-page eviction/reload decisions, dirty/pinned/render-critical protection, transfer budget and IOMMU-gated DMA admission.
- [x] Read-only thermal governor with stale-sensor/error fallback, board-specific limits and OEM-driver-bounded profile requests.
- [x] OPlague -> Reaper v1 telemetry bridge and dedicated GPU contract suite for tree-walk and VM.
- [ ] Native GPU driver adapters for NVIDIA/AMD/Intel, physical VRAM page tables, IOMMU programming, pinned-page DMA and context fault/replay.
- [ ] Native verified crypto, shader-IR verifier, kernel-enforced per-context isolation and device-reset/quiescence path.
- [ ] LZ4/Zstd and hardware texture codecs; the initial VHS codec is RLE/zero/constant/raw and is not advertised as LZ4.
- [ ] Physical hardware measurements and per-board thermal qualification; no voltage or forced overclock controls are enabled.

The Reaper modules are policy contracts executed by the reference runtime. They do not hook CUDA/OpenCL allocations, load a kernel module, write GPU registers, double physical VRAM, or guarantee unchanged frame rate. OPlague v1 currently exports read-only NVIDIA `nvidia-smi` telemetry only; unavailable sensors remain null.

The Qt application is native to the host OS. It is not a kernel-owned DuckOS compositor, window manager, system service or process launcher. The bootable Stage 1 image still halts before a user session.
## Kernel capability broker foundation — 2026-11-25

- [x] Native C11 broker consumes Reaper's canonical 84-operation catalogue; no duplicate permission-name table is maintained.
- [x] Opaque slot/generation tokens are bound to grantee task identity and may be scoped to a resource ID plus resource generation.
- [x] Each authorization checks operation existence, required capability bits, task identity, resource domain and resource generation.
- [x] Delegation requires an explicit delegate right and can only preserve or narrow parent rights and object scope.
- [x] Revoking a parent grant invalidates descendant grants through the token ancestry chain; stale/recycled tokens fail closed.
- [x] Separate display-admin, session-admin and GPU-admin capabilities are enforced independently from ordinary desktop rights.
- [x] CTest covers identity spoofing, capability denial, object-scope mismatch, stale generations, attenuation, rights escalation, revocation and table exhaustion.
- [ ] Connect the broker to the scheduler-owned task structure and syscall/IPC dispatch path; no current user-space call is enforced by this standalone primitive.
- [ ] Add process lifecycle, resource ownership and per-service locks before exposing broker-backed window, input, session or GPU operations.


- [x] Reaper defines the additive DABI64 Desktop Host v1 request/response headers, 84-operation system catalogue, separate desktop capability bits and local frame validators in PR #331.
- [x] DuckOS pins the Reaper DABI64 implementation as a specialist submodule and builds the same validator/catalogue sources rather than maintaining a second wire-format copy.
- [x] DuckOS adds a C11 duplex endpoint queue with owner/peer task-generation checks, request-ID metadata, strict per-side sequence progression, bounded kernel-provided slot storage, backpressure and frame validation.
- [x] CTest covers endpoint initialization, identity mismatch, bidirectional delivery, sequence replay, full/empty queues, small receive buffers, invalid frames and owner-only close.
- [ ] Reaper PR #331 must merge and remain the pinned upstream ABI source before this dependent DuckOS PR can merge.
- [ ] Bind endpoint principals to the scheduler's kernel-owned task objects; do not accept PID, generation or capability claims from user payloads.
- [ ] Add syscall entry, user-memory copy/validation, endpoint registry, locking, wakeups, cancellation and native service dispatch before claiming application-visible IPC.
- [ ] Add kernel capability broker and per-object handle ownership before allowing privileged desktop operations.

The endpoint is an isolated kernel-foundation library tested with host CTest. It is not yet wired into the booted kernel, a syscall handler, process scheduler or user-mode application.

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

These are host-side integrations. They do not provide kernel-level process isolation or prove that the DuckOS image boots.

## Partial or external boundaries

- [ ] Native owned four-level page-table manager and CR3 takeover are implemented on the open PR #162 branch with host tests and BIOS/UEFI QEMU gates; not yet merged or verified by current CI. The branch clones the active Limine hierarchy, applies kernel section permissions and runs a live map/protect/unmap smoke test. This remains single-core and does not yet provide demand paging, copy-on-write, SMP TLB shootdown or per-process address spaces.
- [x] x86_64 CPU exception IDT: vectors 0–31 have interrupt-gate descriptors, normalized assembly stubs and a fatal serial/framebuffer diagnostic path. Host tests validate descriptor fields and the C/assembly frame offsets; BIOS/UEFI QEMU now verifies the post-`lidt` marker. This does not enable maskable interrupts.
- [ ] Owned GDT, TSS and dedicated IST stacks for double fault/NMI; the current handlers still use the active boot stack.
- [ ] PIC/APIC setup, IRQ remapping, timer/keyboard routing and interrupt-safe scheduling.

- [x] Experimental x86_64 Stage 1 boot image (QEMU BIOS/UEFI verification passed): pinned Limine v12.11.1; DuckOS-owned freestanding entry; Boot Info v1 handoff validation; BIOS and UEFI QEMU boot gates; native single-core 4 KiB physical-frame extent allocator over validated USABLE regions, with aligned contiguous allocation, tracked release and adjacent-range coalescing. The kernel allocates and clears one frame through HHDM, releases it, verifies same-address reallocation and emits `DUCKOS_BOOT_OK stage=1`. CI run 45527148367 passed host CTests, freestanding ISO build, BIOS and UEFI QEMU boots; both serial logs report `DUCKOS_BOOT_OK stage=1`. This is not yet a running process/service OS session.
- [x] Host-tested reusable frame allocator contract: alignment, reserved-range exclusion, minimum address, malformed/overlapping/overflowing map rejection, contiguous allocation, partial release, coalescing, reuse and double-free/foreign-free rejection.
- [ ] Page tables, virtual address manager, MMIO and DMA.
- [ ] Actual preemptive scheduler, work stealing, fibers and OS-thread runtime.
- [ ] Shared-memory zero-copy IPC, wakeups and cancellation.
- [ ] PCI/PCIe/USB/ACPI enumeration and driver package parsing.
- [ ] Cryptographic driver signature verification and isolated driver loading.
- [ ] Sensor collection, hardware telemetry and DPC/ISR tracing.
- [ ] BLAKE3 hashing, persistent semantic graph, structural sharing and general CRDT synchronization.
- [ ] GPU command submission, DRM/KMS and accelerated compositor; the initial X11 compositor uses XRender.
- [ ] Freestanding native Reaper compiler/backend and self-hosted compiler.
- [ ] Production boot chain and usable kernel remain incomplete: no virtual-memory manager, external interrupt controller/timer path, process model, syscall layer, driver runtime, filesystem, service supervisor or compositor is present.
- [ ] Process model, syscall ABI and kernel-enforced capabilities.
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

- Mora now has a Qt 6 Widgets host-native adapter and retains the browser preview separately; neither is a kernel-owned desktop session. The Reaper native bridge is a policy-only event envelope pending freestanding runtime, DABI64/IPC transport and kernel service integration.
- User-space maintenance utilities are not kernel services, a compositor, a bootloader, a driver manager or proof of a bootable operating-system image.
- Catalogued applications and proposed DAK services remain specifications until executable implementations and integration tests exist.
- Kernel, boot, process, filesystem, compositor, driver and capability-enforcement work stays partial or planned until the relevant native code and target-platform tests are present.
- Each release review must trace requirement → design → source → tests → CI → documentation → versioned contract and retain rollback or recovery evidence for risky changes.

The existing implemented/partial boundary list above remains authoritative. This standard does not promote any partial or planned subsystem automatically.


## Seven-subsystem Desktop integration — 2026-11-25

- [x] Added seven Reaper policy modules for appearance, native shell scene/events, window/workspace behavior, system UI state, DABI64 application admission/lifecycle/IPC, adaptive input/gaming profiles and production evidence gates.
- [x] Added desktop_shell_tests.rpr for all seven areas and CI execution through both Reaper tree-walk and VM engines.
- [x] Extended mora/theme.json with glass/acrylic/matte materials, interaction states, iconography rules and wallpaper-selection policy.
- [x] Imported six local Figma wallpaper representatives, one for each of the six frame series. The remaining 60 frames remain unbundled.
- [x] Added a Qt 6 native Mora Appearance page, persistent local wallpaper selection, a host-session status page and host-window grid/column/focus arrangements.
- [ ] Verify the new Reaper contract suite in GitHub Actions before merge.
- [ ] Verify the updated Qt 6 build and native Mora smoke test in GitHub Actions before merge.
- [ ] Implement the kernel-owned compositor, renderer, input service, Window Manager, virtual desktops, Greeter, notification/power services, DABI64 loader, process manager and capability broker. Reaper contracts in this change do not implement these privileged mechanisms.
- [ ] Import and validate the remaining 60 Figma frames as separate local selections.

The native wallpaper selector and host-window arrangements are real Mora host-application features. They do not imply a DuckOS kernel desktop session. The current Stage 1 kernel still halts before user-session startup.

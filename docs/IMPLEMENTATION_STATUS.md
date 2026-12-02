# DuckOS implementation status

Updated: 2026-11-25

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

- [x] x86_64 CPU exception IDT: vectors 0–31 have interrupt-gate descriptors, normalized assembly stubs and a fatal serial/framebuffer diagnostic path. Host tests validate descriptor fields and the C/assembly frame offsets; BIOS/UEFI QEMU now verifies the post-`lidt` marker. This does not enable maskable interrupts.
- [ ] Owned GDT, TSS and dedicated IST stacks for double fault/NMI; the current handlers still use the active boot stack.
- [ ] PIC/APIC setup, IRQ remapping, timer/keyboard routing and interrupt-safe scheduling.

- [x] Experimental x86_64 Stage 1 boot image (QEMU BIOS/UEFI verification passed): pinned Limine v12.11.1; DuckOS-owned freestanding entry; Boot Info v1 handoff validation; BIOS and UEFI QEMU boot gates; native monotonic 4 KiB physical-frame allocator over validated USABLE regions. The kernel allocates and clears one frame through HHDM and emits `DUCKOS_BOOT_OK stage=1`. CI run 45527148367 passed host CTests, freestanding ISO build, BIOS and UEFI QEMU boots; both serial logs report `DUCKOS_BOOT_OK stage=1`. This is not yet a running process/service OS session.
- [x] Host-tested frame allocator contract: alignment, reserved-range exclusion, minimum address, malformed/overlapping/overflowing map rejection and exhaustion.
- [ ] Reusable frame allocator/free path, page tables, MMIO and DMA.
- [ ] Actual preemptive scheduler, work stealing, fibers and OS-thread runtime.
- [ ] Shared-memory zero-copy IPC, wakeups and cancellation.
- [ ] PCI/PCIe/USB/ACPI enumeration and driver package parsing.
- [ ] Cryptographic driver signature verification and isolated driver loading.
- [ ] Sensor collection, hardware telemetry and DPC/ISR tracing.
- [ ] BLAKE3 hashing, persistent semantic graph, structural sharing and general CRDT synchronization.
- [ ] GPU command submission, DRM/KMS and accelerated compositor; the initial X11 compositor uses XRender.
- [ ] Freestanding native Reaper compiler/backend and self-hosted compiler.
- [ ] Production boot chain and usable kernel remain incomplete: no reusable memory manager, interrupts, process model, syscall layer, driver runtime, filesystem, service supervisor or compositor is present.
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

- Mora browser-shell behavior, local preferences and catalog entries are tracked separately from native DuckOS services.
- User-space maintenance utilities are not kernel services, a compositor, a bootloader, a driver manager or proof of a bootable operating-system image.
- Catalogued applications and proposed DAK services remain specifications until executable implementations and integration tests exist.
- Kernel, boot, process, filesystem, compositor, driver and capability-enforcement work stays partial or planned until the relevant native code and target-platform tests are present.
- Each release review must trace requirement → design → source → tests → CI → documentation → versioned contract and retain rollback or recovery evidence for risky changes.

The existing implemented/partial boundary list above remains authoritative. This standard does not promote any partial or planned subsystem automatically.


## Core subsystem MVP — 2026-11-25

- [x] 40 additional Reaper policy contracts cover process lifecycle and capability attenuation, virtual-memory ranges and page-fault decisions, VFS paths and mounts, networking, graphics, audio, mandatory access control, architecture/device targets, init policy and accessibility.
- [x] Contract suite exercises the reference-runtime tree-walk engine and VM engine in GitHub Actions.
- [ ] Native execution remains pending: these contracts do not create processes, map hardware pages, mount filesystems, send packets, render through a GPU or enforce kernel security boundaries.

This MVP expands policy coverage only. It does not promote a Reaper reference contract into a native DuckOS service or driver.


## DuckBoot Core — UEFI integration, 2026-11-25

- [x] Dedicated feature branch created; the main branch has not yet integrated DuckBoot.
- [x] Caller-owned BootArena with checked arithmetic, power-of-two alignment, bounded allocation, checkpoints and optional clearing.
- [x] Bounded configuration parser with duplicate/unknown-key rejection, path traversal rejection and timeout validation.
- [x] ELF64 x86-64 ET_EXEC inspector with checked program-header bounds, canonical virtual ranges, a 32-segment cap, page-overlap rejection, executable-entry validation and W^X rejection.
- [x] DuckBoot handoff envelope v1 defined separately from pointer-free DuckOS Boot Info v1.
- [x] Host CMake/CTest coverage for arena, configuration and ELF validation; local GCC 14.2 Release build passed with warnings-as-errors.
- [x] x86-64 UEFI application cross-compiled and linked as PE32+ EFI application using Clang/lld-link.
- [x] Separate high-half DuckBoot ELF64 kernel compiled and linked; real output accepted by the ELF64 inspector with three load segments.
- [x] UEFI implementation includes Loaded Image, Simple File System and GOP discovery; bounded kernel/config reads; physical PT_LOAD copy and BSS zeroing; four-level page tables; identity/HHDM mappings; segment permissions; EFI memory-map normalization; Boot Info v1 validation; ExitBootServices retry; and the CR3/stack/kernel handoff trampoline.
- [x] Separate kernel entry consumes DuckBoot handoff v1, validates Boot Info, initializes the early frame allocator and emits a DuckBoot-specific serial marker.
- [x] BIOS remains available through the existing pinned Limine fallback; its config now points to a separately named Limine kernel image.
- [x] QEMU UEFI test tightened to require DUCKOS_BOOT_OK stage=1 loader=duckboot, preventing a Limine UEFI boot from being counted as DuckBoot success.
- [x] Build the hybrid BIOS/UEFI ISO and verify both firmware paths in QEMU/OVMF. GitHub Actions run 45640060710 passed BIOS and DuckBoot UEFI; the UEFI serial log contains `DUCKOS_BOOT_OK stage=1 loader=duckboot handoff=v1 frames=1`. The bootable ISO, checksum and serial logs were uploaded as an artifact.
- [ ] Native BIOS Stage 1/Stage 2 implementation.
- [ ] Interactive menu, script engine, own FAT32/ext-family drivers, Multiboot2, PXE/TFTP/HTTP, Secure Boot verification, signatures and authenticated rollback.

The current feature branch contains a first-party UEFI loader path but is not yet a GRUB-class replacement. It uses UEFI Simple File System rather than shipping filesystem drivers, loads fixed-address x86-64 ET_EXEC kernels, requires NX and four-level paging, and has bounded memory-map capacity. BIOS still uses Limine.
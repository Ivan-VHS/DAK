# DAK + DAK ANTHEM — dual operating-system completion program v1

**Status:** authoritative product boundary and implementation program  
**Repository:** `Ivan-VHS/DAK`  
**Desktop OS:** DAK  
**Mobile OS:** DAK ANTHEM  
**System language:** Reaper (where the native toolchain is qualified)  
**Native boundary:** C11/C17 and assembly only where required by boot, ABI or platform contracts

This document joins the desktop and mobile operating-system work into one product architecture. It is a completion plan and current-state record, not a claim that either operating system is already production-complete.

## 1. Product decision

DAK and DAK ANTHEM are two operating-system products with shared engineering governance and explicit platform boundaries.

| Product | Target | Primary shell | First platform |
|---|---|---|---|
| **DAK** | Desktop/workstation OS | **Mora** | Native x86_64 boot and kernel path for Intel/AMD |
| **DAK ANTHEM** | Smartphone/mobile OS | **ANTHEM mobile shell** | AOSP-compatible platform, Linux GKI and Treble HAL on a qualified ARM64 device |

The products share versioned contracts, application metadata, identity principles, security policy, design quality and selected platform-neutral services. They do **not** share one kernel, one device ABI, one compositor or an assumption that a desktop driver works on a phone.

Product names are fixed: the desktop OS is **DAK** and the mobile OS is **DAK ANTHEM**. **Reaper** is the programming language/toolchain, not an operating-system name.

## 2. Platform decisions and boundaries

### 2.1 DAK desktop

The primary desktop target is x86_64 Intel/AMD. The native boot path, kernel and DABI64 process boundary are the authority for desktop OS functionality. Mora is the only desktop session shell.

The native desktop currently built with Qt is a host application and qualification surface. It is useful for developing and testing the Mora experience, but it is not the compositor or a session launched by the DAK kernel. The browser shell is likewise a preview surface.

Elbrus/E2K remains a separately qualified architecture target. It must not weaken x86_64 ABI, scheduler, memory or security contracts.

### 2.2 DAK ANTHEM mobile

The first practical hardware route is an AOSP-compatible platform using Linux GKI and the selected device's vendor BSP/Treble HAL interfaces. This is a platform baseline, not the product identity: DAK owns the system policy, native services, mobile shell, application integration, security configuration, updates and release qualification.

The target phone is **not selected**. Until an exact manufacturer, model, codename, SoC, bootloader and recoverable firmware baseline are approved, no device tree, vendor blob set, partition map, flash script or installable phone image may be claimed.

### 2.3 Experimental Linux-native ANTHEM track

`mobile-dak/os/` contains an independent Linux/ARM64 architecture and the host-testable AnthemBus v1 C11 protocol library. Preserve this work as a research/porting track. It is not the first release path and must not be merged into the AOSP/GKI delivery claim.

The Linux-native track becomes a product delivery candidate only after a specific supported device, kernel source/configuration, device tree, driver coverage, boot chain, recovery path and end-to-end tests are demonstrated. The existence of AnthemBus or a service manifest does not establish a bootable Linux mobile OS.

### 2.4 Shell and preview boundaries

- `mora/`, `desktop/` and `desktop-native/` represent Mora desktop experience surfaces. Only a kernel-launched, capability-backed session qualifies as the DAK native desktop.
- `mobile-dak/` contains the ANTHEM PWA/reference shell, Android companion surface, application catalogue and adapters. A PWA or APK is not an OS image.
- `mobile-os/` owns the AOSP/GKI mobile OS policy/core and device-port documentation.
- `mobile-dak/os/` owns the experimental Linux-native ANTHEM protocol/OS track.
- `mobile/` owns the ANTHEM visual language and design assets.

## 3. Canonical repository map

| Area | Canonical responsibility | Evidence boundary |
|---|---|---|
| `boot/`, `kernel/`, `foundation/` | DAK x86_64 boot, low-level contracts, kernel mechanisms | Source presence is not a complete process/session implementation |
| `runtime/`, `rootfs/`, `services/`, `spec/`, `security/` | DAK user-space/runtime/service/security contracts | Each service needs native implementation and integration evidence |
| `desktop-native/` | Host-native Mora desktop | Host application build is not a kernel-launched desktop |
| `desktop/`, `mora/` | Desktop shell/reference UX and app catalogue | Preview or shell tests do not prove kernel execution |
| `mobile-os/` | DAK ANTHEM policy core, portable native runtime contracts, AOSP/GKI port plan | C11 tests do not prove Android framework or hardware integration |
| `mobile-dak/android/` | ANTHEM Android companion application | APK build is not a ROM or system image |
| `mobile-dak/` | ANTHEM PWA, touch shell, catalogue and shared adapters | Browser APIs do not provide privileged OS authority |
| `mobile-dak/os/` | Experimental Linux-native ANTHEM and AnthemBus | Protocol tests do not prove a daemon, kernel, compositor or phone boot |
| `mobile/` | ANTHEM BLACKLINE visual system | Visual concepts are not native system services |
| `projects/`, `integrations/` | First-party apps and versioned ecosystem adapters | A catalogue tile is not an integrated or release-ready application |

Domain logic stays with its owning project. Integrations use versioned schemas, bounded adapters and explicit provenance; they do not copy private implementation code or silently create second versions of the same subsystem. Audio/DSP ownership remains with VentuSample.

## 4. Current implementation truth

The following table records the current repository claims and their real boundary.

| Capability | Present implementation | Still required before product claim |
|---|---|---|
| DAK x86_64 boot | Experimental Limine handoff, boot-info validation, early frame allocation, boot diagnostics and bounded early structures | Reusable physical/virtual memory, interrupts/timers, SMP, scheduler, address spaces, process isolation, syscall enforcement, persistent VFS, device drivers and a boot-to-user-session path |
| DAK native contracts | Tested C APIs for selected boot, memory, capability, event and desktop contracts | Kernel integration at the actual privilege boundary and end-to-end negative tests |
| Mora desktop | Native Qt host desktop and browser reference surfaces | Native kernel graphics/input providers, compositor/window manager, DABI64-launched shell session and real hardware qualification |
| DAK ANTHEM policy | Portable C11 feature policies for context, outbox, power, collections, one-hand mode, privacy audit, focus, local-vision admission, color, sandbox, hibernation, ledger and simplicity mode | Platform daemons, durable stores, Android framework hooks, SELinux policy, AppOps/permission integration and verified system effects |
| ANTHEM low-level core | Host-portable C11 boot metadata, capability-space, damage tracking, read-only power evaluation, bounded pipeline, page-pool/scheduler/IPC/arena primitives | ARM64 exception/EL, MMU/page tables, GIC, context switching, physical allocator integration, syscall enforcement, real drivers and board bring-up |
| ANTHEM Android surface | Jetpack Compose/JNI companion and bounded native adapters; CI build recipe exists | Reproducible wrapper/locked dependencies, platform services, production signing, device lifecycle testing and integration into a system image |
| ANTHEM PWA | Touch-first installable web reference with offline shell/catalogue | Remains a preview; cannot supply kernel authority or native device control |
| AnthemBus | C11 framing, payload bounds, peer-identity helper, exact capability/epoch/expiry grant checks and socket helpers with host tests | Server/daemon, authenticated grant authority, schema-validated dispatch, quotas, service supervisor and real Linux device target |
| Mobile firmware | Architecture and release gates documented; device not selected | Device-specific platform build, signed boot chain, SELinux enforcing, HAL/VINTF, recovery, OTA and physical-device qualification |

A capability advances through these distinct states: **specified → implemented → tested → integrated → release-verified**. Do not promote it based on a design file, catalogue entry, host-only contract test or successful UI preview.

## 5. DAK desktop completion sequence

The desktop work must advance as a single boot-to-session vertical slice, then widen hardware coverage.

### D0 — reproducible boot baseline
- Pin the bootloader/toolchain inputs and record the exact image profile.
- Build the freestanding image and initramfs deterministically.
- Keep firmware handoff validation bounded and fail closed.
- Preserve serial logs and machine-readable boot evidence for every QEMU profile.

**Exit:** repeatable QEMU boot reaches the expected kernel diagnostic state; malformed boot information and memory-map overlaps are rejected.

### D1 — memory and interrupt ownership
- Implement reusable physical-frame allocation/free with reserved-range exclusion, fragmentation and exhaustion handling.
- Integrate page-table map/unmap/protect/query, user/kernel separation, canonical-address checks and TLB invalidation.
- Own GDT/TSS/IST and complete exception/interrupt entry contracts.
- Add APIC/IOAPIC discovery, timer calibration and deferred interrupt work.

**Exit:** QEMU tests prove mapping permissions, W^X, expected page faults, timer delivery and interrupt-state preservation. SMP features remain gated until cross-CPU ownership is tested.

### D2 — process and DABI64 execution
- Establish per-process address spaces, guarded kernel stacks and a tested context switch.
- Implement syscall dispatch with caller, ABI-version, capability, parameter and resource validation.
- Load bounded ELF executables with validated headers, segments, entry point, stack, argv and environment.
- Start one isolated Ring 3 process and report deterministic exit/failure state.

**Exit:** a DAK-native test executable starts through the real loader and syscall path; invalid images, addresses and capabilities are rejected.

### D3 — storage, VFS and user-space lifecycle
- Bring up a block-device contract and at least one supported filesystem with crash-safe metadata rules.
- Mount the root filesystem and start a minimal init/service supervisor.
- Add authenticated local IPC, capability grants/revocation and bounded service restart policy.
- Keep host-side simulation distinct from kernel-enforced operations.

**Exit:** a user process reads/writes an isolated test file, exchanges a bounded IPC message and is terminated/restarted under tested policy.

### D4 — native desktop session
- Integrate framebuffer/graphics, display discovery, input, keyboard, pointer and focus policy.
- Implement the native compositor/window manager and a real session lifecycle.
- Launch Mora from user space through DABI64, not from a browser or host Qt executable.
- Integrate settings, files, terminal, package and recovery surfaces only when their backing services exist.

**Exit:** QEMU demonstrates a kernel-launched Mora session; target PC hardware then passes display, input, suspend/resume and recovery qualification.

### D5 — distribution and release
- Complete signed package metadata, installer, update transaction, recovery environment and rollback.
- Add networking only with validated device drivers and least-privilege service boundaries.
- Publish SBOM, source/toolchain provenance, checksums and licensing notices.
- Test clean install, upgrade, interrupted update, rollback, data preservation and recovery.

**Exit:** a reproducible, signed and recoverable DAK release boots from supported hardware into a usable native session.

## 6. DAK ANTHEM mobile completion sequence

### A0 — freeze target and provenance
- Select one exact phone model/codename and supported vendor firmware baseline.
- Verify bootloader unlockability, restore procedure, kernel/BSP source availability and licensing.
- Pin the AOSP manifest, GKI revision, device tree, vendor interface and toolchain.
- Record modem, GPU, camera, audio, sensor, display, touch, Wi-Fi, Bluetooth, GNSS and power dependencies.

**Exit:** a reproducible target manifest and a tested restore path exist. No generic flash command or guessed partition name is permitted.

### A1 — establish a known-good platform
- Build the unmodified or minimally modified reference platform.
- Boot it on the selected physical device and preserve boot/logcat/pstore evidence.
- Verify display, touch, storage, charging, suspend/resume and recovery.
- Verify radio, Wi-Fi, Bluetooth, GNSS, camera, audio, sensors and GPU individually.

**Exit:** the baseline phone works before DAK changes are introduced; every unavailable vendor component is recorded.

### A2 — secure DAK platform integration
- Integrate DAK ANTHEM services through stable framework/HAL interfaces.
- Keep SELinux Enforcing; assign service identities and least-privilege domains.
- Use hardware-backed keystore and file-based encryption where available.
- Validate Binder/IPC callers, capability grants, session epochs, quotas, revocation and audit.
- Keep local data local by default; export/sync requires explicit user intent.

**Exit:** service-level tests, SELinux review, permission/AppOps tests and threat-model review pass on the target device.

### A3 — native ANTHEM experience
- Deliver the boot, setup, lock screen, home/Today, launcher, quick controls, notification shade and task switching.
- Integrate touch navigation, safe areas, adaptive layout, keyboard/stylus input, dynamic text, screen readers and reduced motion.
- Connect battery, thermal, radio, storage and performance indicators only to timestamped system providers.
- Preserve BLACKLINE visual identity and semantic colors; no invented telemetry or mock system controls.

**Exit:** every visible system control has a working platform API or is explicitly disabled/unavailable; accessibility and lifecycle tests pass.

### A4 — applications and system services
- Integrate Settings, Files, package installation, permissions, privacy dashboard, update/recovery, phone and messaging through real native services.
- Move catalogue entries to implemented only when a package, adapter, capability manifest and tests exist.
- Keep cross-project app logic behind versioned adapters; VentuSample remains the only audio/DSP implementation owner.
- Add offline/local workflows and a safe, documented account/data migration path.

**Exit:** first-party core applications operate on the reference device with denied, offline, empty, error and recovery states covered.

### A5 — secure release and qualification
- Generate signed boot/system images and AVB metadata with protected release keys.
- Enforce rollback protection and encrypted user data.
- Implement inactive-slot update, post-boot health confirmation and rollback/recovery.
- Produce SBOM, provenance, checksums, licenses, privacy/data policy and support instructions.
- Pass CTS/VTS as applicable, SELinux review, IPC fuzzing, update interruption, radio, battery, thermal and physical-device regression tests.

**Exit:** the signed DAK ANTHEM image installs, boots, updates, rolls back and recovers on the declared device matrix.

## 7. Shared cross-product contracts

1. **Identity:** one DAK desktop product and one DAK ANTHEM mobile product; no aliasing of either product name.
2. **Language:** Reaper is written exactly as **Reaper**. A Reaper source file or policy mirror does not prove native execution.
3. **Security:** no ambient authority; privileged operations require a versioned capability, authenticated caller, bounded arguments, revocation and evidence.
4. **State:** unknown is not zero, healthy or online. UI must render unavailable/unknown when no provider exists.
5. **Applications:** domain logic has one owner; cross-platform frontends use shared versioned domain contracts rather than copy-pasted subsystem implementations.
6. **Design:** retain each product's established palette and semantics. Mora's DAK palette and ANTHEM's BLACKLINE palette remain distinct; shared quality principles do not flatten product identity.
7. **Testing:** host contract tests, QEMU tests, Android emulator tests and physical-device tests are separate evidence classes.
8. **Supply chain:** pin external sources, verify hashes, preserve licences/notices, generate SBOM and protect signing keys.
9. **Recovery:** every persistent update or destructive device operation has a tested rollback/recovery path.
10. **Honest release language:** never call a PWA, APK, Qt host app, C11 policy library, protocol test or concept drawing a completed operating system.

## 8. CI and acceptance ownership

Keep the existing focused workflows and make their coverage overlap intentionally:
- DAK kernel/boot workflows own x86_64 image and QEMU evidence.
- Native desktop workflows own host Mora build and UI tests.
- `dak-mobile-os-policy.yml` owns the portable ANTHEM C11 policy/core/runtime tests and sanitizer lane.
- `dak-anthem-mobile.yml` owns PWA/catalogue, Android companion, native Continuum, host Mora integration and the experimental AnthemBus test lane.
- Release workflows own signing/provenance/device evidence; ordinary CI must never use production signing keys or flash hardware.

A green contract workflow is evidence for the tested host/target lane only. It is not a general release approval.

## 9. Immediate engineering order

1. Keep the product/architecture decision and completion matrix in this document as the single reference for desktop/mobile boundaries.
2. Make the ANTHEM CI lane test the Linux-native AnthemBus library as well as the current PWA, Android and Continuum surfaces.
3. Keep the x86_64 desktop boot-to-userland slice ahead of broad desktop feature claims.
4. Select and qualify one ANTHEM reference phone before any ROM/device-tree/firmware work.
5. Promote feature maturity only with source, focused tests, integration evidence and a documented recovery path.

The completion target is two usable, independently bootable and recoverable operating systems—not a larger catalogue of mock controls or unconnected specifications.

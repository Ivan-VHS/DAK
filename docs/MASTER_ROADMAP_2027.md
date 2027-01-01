# DAK — Единый мастер-роадмап ОС и платформы · 2027

**Document ID:** DAK-MASTER-ROADMAP/2.0.0  
**Task:** 2027-01-01-portfolio-roadmap-auto-realization  
**Authority:** Native source + tests + CI + QEMU/hardware receipts establish maturity. This document owns priority, dependency order and acceptance.

## 0. Single-source rule

This is the only combined DAK roadmap. Kernel, mobile, desktop, service, application and release specifications remain detailed subordinate contracts. Historical documents are retained; their useful requirements are integrated here, but old status labels are not proof.

Order of authority: (1) exact source/test/CI/target evidence; (2) this master; (3) versioned ABI, schemas and registries; (4) subsystem specifications; (5) historic plans, ideas, mockups and audit snapshots.

A host build is not a bootable OS. A host UI is not a kernel-owned desktop session. A Reaper policy contract is not native enforcement. A QEMU boot is not hardware qualification. A capability catalogue entry is not a running service.

## 1. Two independent operating-system tracks

| Track | Product identity | Owns | Must remain independent |
|---|---|---|---|
| **DAK Desktop OS** | Experimental x86_64 desktop OS | Boot, kernel, DABI64, services, devices, storage, Mora desktop and desktop apps | Its native boot image, system tree, builds, configs, tests and release gates |
| **DAK Anthem** | Native mobile OS for phones and tablets | Mobile boot/runtime, power-aware scheduler, touch/display/radio/sensor, mobile storage, UI/compositor and mobile security | Separate source subtree, target profiles, builds, configs, tests, device matrix, images and release train |

Common code is permitted only in explicitly designated shared libraries/contracts with a named owner, ABI, platform constraints and tests. Do not fuse mobile and desktop boot, scheduler or device stacks merely to reuse names. Develop the two tracks in parallel where dependencies permit.

## 2. DAK Desktop OS architecture and dependency order

**Known baseline:** experimental Limine BIOS/UEFI handoff; versioned Boot Info v1; C11 host validation; x86_64 freestanding Stage 1; early frame allocation; owned page-table work; exception IDT foundation; Qt 6/C++20 Mora host shell; Reaper policy contracts and native build tooling. Stage 1 and host-tested components do not imply a complete process kernel or installable desktop OS.

| Layer | Canonical responsibility | Exit evidence |
|---|---|---|
| Boot/firmware | Limine handoff, BootInfo validation, memory map, kernel entry, serial/framebuffer diagnostics | BIOS+UEFI QEMU logs tied to image SHA; malformed handoff rejected |
| CPU/interrupt | GDT/TSS/IST, IDT, APIC/IOAPIC, timers, per-CPU state, exception/IRQ entry | Register-frame, IRQ routing, EOI, timer and multicore tests |
| Memory | PMM, allocate/free/reclaim, page tables, address spaces, heap, MMIO/DMA | Ownership, overflow, permission, TLB and rollback tests |
| Execution | Task/thread/process lifecycle, stacks, context switch and scheduler | QEMU process isolation, preemption, teardown and stale-handle tests |
| DABI64/syscalls | Versioned Process ABI, object handles, syscall dispatch, user-pointer validation | ABI-layout and Ring-3 positive/negative tests |
| Trust/capabilities | Issuance, attenuation, revocation, resource leases and audit journal | Unknown, stale and over-broad grants fail closed |
| IPC/services | Bounded IPC, shared memory, supervisor, service restart and event streams | Lifecycle, cancellation, restart, capacity and authorization tests |
| Storage | VFS, filesystem providers, package/resource loader and WAL/recovery | Crash injection, path checks, persistence and recovery fixtures |
| Device/I/O | Driver ABI, device broker, DMA/IOMMU, network/graphics/audio services | Provider conformance and per-device target qualification |
| Session/Desktop | Native user session, compositor, windows, input, accessibility and app broker | Real process/window lifecycle through kernel-owned services |
| Release | Reproducible image, manifests, SBOM/license/provenance, update and recovery | Clean build, signed integrity manifest and target boot matrix |

### Fifteen hardening tracks

1. Verified boot and boot-chain integrity.
2. Physical and virtual memory ownership/permissions.
3. CPU discovery, per-CPU state and scheduler.
4. Interrupt/event ingress with bounded top halves.
5. Driver/device lifecycle and DMA ownership.
6. Syscall and DABI64 Process ABI.
7. Security and capability boundaries.
8. IPC/shared-memory ownership.
9. VFS, storage and write-ahead recovery.
10. Network core and bounded packet handling.
11. Mora Shell authorization and undo.
12. Service lifecycle, supervision and AETHER-PULSE budgets.
13. Panic diagnostics and recovery.
14. Update/package transaction and anti-rollback.
15. Target-qualified release and installation.

The optional 50 GB distribution idea is not a repository/image size requirement. Only real, licensed payloads with owner, version, provenance and hash may enter a release.

### Desktop delivery waves

- **D0 — Boot/host contracts:** freeze BootInfo v1, Limine pin, linker layout and malformed-range validation.
- **D1 — Freestanding x86_64:** BIOS+UEFI QEMU marker, ISO checksum and serial receipt; still Stage 1.
- **D2 — Memory:** reusable PMM, allocation/free/reclaim, owned page tables, kernel heap, W^X/NX and TLB invalidation.
- **D3 — CPU:** GDT/TSS/IST, IDT, APIC, timers, AP startup and per-CPU state.
- **D4 — Execution:** scheduler, process/thread objects, context switch, guarded stacks and Ring-3.
- **D5 — ABI/trust:** DABI64 syscalls, handle lifecycle, capability ledger and revocation.
- **D6 — Services:** IPC, supervisor, resource quotas, service restart, event streams and recovery epochs.
- **D7 — Storage:** VFS, filesystem, package manager, write-ahead journal, atomic update and recovery.
- **D8 — Device fabric:** driver ABI, device broker, DMA/IOMMU, network, graphics and input providers.
- **D9 — Native session:** kernel-owned window/surface/compositor lifecycle and Mora integration.
- **D10 — Applications:** DAK app broker, consent, user-space game/app launch; Wine/Proton/DOSBox remain external providers.
- **D11 — Release:** reproducible image, signed/provenance manifests, installer/recovery and target support matrix.

## 3. DAK Anthem mobile OS

DAK Anthem is a complete mobile OS direction for phones/tablets, not a media player, music environment or desktop skin.

| Wave | Mobile capability | Acceptance |
|---|---|---|
| A0 | Product/device matrix, boot contract, partitions and recovery model | Named device target, firmware source and exact boot chain |
| A1 | Mobile boot/runtime and isolated memory/CPU domains | Host tests plus emulator/device boot |
| A2 | PMM, VM, kernel heap and mobile memory pressure | OOM/reclaim and foreground/background stress |
| A3 | Mobile scheduler, power states, suspend/resume | Wake latency, thermal and battery-profile evidence |
| A4 | Touch/display/compositor/window/task model | Touch, rotation, DPI, frame pacing and accessibility |
| A5 | Wi-Fi/cellular/Bluetooth/GPS service boundary | Provider/driver availability, permission and disconnect recovery |
| A6 | Sensors, camera, audio endpoint and thermal services | Typed APIs, permission gates and hardware qualification |
| A7 | Mobile filesystem, app packages, update and recovery | Signed manifests, atomic update, rollback and data preservation |
| A8 | App sandbox, privacy and permission model | Isolation and capability-revocation tests |
| A9 | Settings, notifications, input, accessibility and system apps | End-to-end interaction tests on named devices |
| A10 | Device qualification and stable release | Reproducible image, supported-device matrix and recovery drill |

### Existing Anthem foundation and limitations

A separate C11 host-testable runtime and Reaper policy contracts provide bounded page accounting, arena, fixed event queue, rectangle geometry, capability-mask and frame-budget helpers. These are host primitives, not a bootable mobile kernel, physical allocator, hard-real-time scheduler, filesystem, display driver or radio stack. Bind them to actual kernel ownership, locking, interrupts and device contracts before privileged use. The detailed source record is docs/architecture/DAK_ANTHEM_MOBILE_RUNTIME_IMPLEMENTATION.md.

## 4. Mora native desktop

- **M0 — Host shell:** Qt 6 desktop, catalogue, search, theme, status and testable interaction states.
- **M1 — Freestanding UI core:** C11 UI primitives, software compositor/layout and boot-to-native test pattern.
- **M2 — System integration:** kernel IPC, window/surface lifecycle, input routing, system bar, workspaces and first native app.
- **M3 — App ecosystem:** Reaper/VentuSample views through versioned DABI64 APIs, consent and resource isolation.
- **M4 — Qualification:** accessibility, recovery UI, keyboard navigation, performance, security review and release evidence.

The present Qt shell uses host OS windows. Workspace tabs, catalogue cards and offscreen tests do not prove kernel-managed desktops, native process launch, GPU acceleration or compositor ownership. The launcher must route through the approved app broker and must never execute manifest shell strings.

## 5. Runtime Capability Completion — RCC-0…RCC-4

- **RCC-0 Discover:** inventory named features and source-backed implementation gaps.
- **RCC-1 Specify:** freeze typed intent, owner, ABI generation, capabilities, limits and errors.
- **RCC-2 Implement:** add real native/provider code with positive, negative and boundary tests.
- **RCC-3 Operate:** verify lifecycle, health, isolation, load/unload, rollback and recovery.
- **RCC-4 Qualify:** verify on exact target and emit revision-bound receipt, compatibility and approval record.

RCC cannot rewrite the kernel or generate privileged code from a desktop click. Reaper owns policy; DAK's capability broker is the authority; generated modules cannot mint or widen grants.

## 6. Language and portfolio ownership

- Reaper owns language semantics, typed requests, policy, Plan IR and user-space orchestration; Typed IR and Plan IR are distinct and neither grants authority.
- Pytyliki/KREMNIY owns bounded native mechanisms, target/layout/ABI primitives and hardware evidence.
- OPlague is the read-only device/package evidence provider. Its retired driver-transaction proposals are not an implementation target; DAK alone owns privileged device lifecycle.
- VentuSample exclusively owns audio creation, DSP, mixing and output. DAK provides an authorized audio endpoint, not a duplicate DSP engine.
- HopeYouRise is a reusable engine; Potreby is a separate game; DIND is video/animation production; Noi is media review; Kaskad is research.
- Builder-UPT owns build/test/package receipts; SAM owns GitHub issue/PR/auto-merge request and remote reconciliation.

## 7. Global quality, security and release gates

Every public request validates version, identity, length, alignment, permissions, budget and ownership before mutation. Every subsystem adds success, malformed, overflow, denied, timeout, cancellation, restart and rollback tests as applicable. Host, QEMU BIOS, QEMU UEFI, physical x86_64, mobile emulator and physical mobile device remain separate target profiles. Preserve pinned sources, compiler versions, artifact digests, SBOM/license information and boot logs. No driver install, firmware flash, deployment, destructive cleanup, secret rotation or release publication without explicit approval and target evidence.

### Candidate verification commands

Desktop host and kernel lanes (reconcile target names with exact CMake/Make manifests before running):

    npm test
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    make -C native kernel initramfs test services-test
    make -C native compat-test

Mora host-native UI lane:

    cmake -S desktop-native -B build/desktop -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/desktop --target dak-desktop dak-mora-shell-tests --parallel 2
    QT_QPA_PLATFORM=offscreen ctest --test-dir build/desktop --output-on-failure -R native-mora-shell-composition

A command is not a passing result until it runs on the exact PR head. Keep host, QEMU and hardware receipts distinct.

## 8. Source and history register

- docs/IMPLEMENTATION_ROADMAP.md — native baseline and D0–D2 evidence.
- docs/FULL_SYSTEM_IMPLEMENTATION_PLAN.md — full-system domains and release gates.
- docs/DAK_KERNEL_ARCHITECTURE_V2.md — kernel layers and ownership.
- docs/DAK_CORE_HARDENING_RELEASE_PLAN_V1.md — fifteen hardening tracks.
- docs/DAK_LANGUAGE_AND_EXECUTION_ARCHITECTURE_V1.md — Reaper/Pytyliki/Ventu semantics and authority.
- docs/MORA_NATIVE_DESKTOP_IMPLEMENTATION_V1.md — Qt host shell, interaction and qualification.
- docs/RUNTIME_CAPABILITY_COMPLETION_V1.md — RCC lifecycle and fail-closed policy.
- docs/architecture/DAK_ANTHEM_MOBILE_RUNTIME_IMPLEMENTATION.md — separate mobile runtime foundation and current limitations.
- docs/THIRTEEN_WAVES_IMPLEMENTATION.md — historical cross-repo hardening record; not a current release proof.
- docs/PORTFOLIO_ROADMAP_2027.md — previous portfolio roadmap, now a compatibility index.
- README.md and docs/IMPLEMENTATION_STATUS.md — product identity and implementation/evidence snapshot.

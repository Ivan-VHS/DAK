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


## 11. Complete legacy planning-source inventory

The following source paths were present in this repository tree when this master was rebuilt. Their requirements, architecture decisions, lists and acceptance constraints are consolidated in the master sections above. They remain available as detailed source/history; their original maturity words are not implementation evidence. If a source changes, update this inventory and the relevant master requirement together.

- docs/AETHER_PULSE_ARCHITECTURE_V1.md
- docs/APP_RELEASE_AND_RUNTIME_SPEC_V1.md
- docs/ARCHITECTURE.md
- docs/ARCHITECTURE_2.md
- docs/ARCHITECTURE_TRANSITION_2026.md
- docs/AUTONOMOUS_REPOSITORY_TO_RELEASE_V1.md
- docs/BAV_ECOSYSTEM_ARCHITECTURE_V1.md
- docs/BAV_UNIFIED_ARCHITECTURE_V1.md
- docs/BAV_UNIFIED_RELEASE.md
- docs/BOOT_ATLAS_NOTATION_V1.md
- docs/BUILD_CONTRACTS.md
- docs/CAPABILITY_BROKER.md
- docs/CAPABILITY_CONSUME.md
- docs/CAPABILITY_LEDGER_BUILD_V1.md
- docs/CHAT_BACKLOG.md
- docs/CHRONOSCROLL_HISTORY_CONTRACT_V1.md
- docs/DAK_128_LEVEL_ADDRESS_FABRIC_V1.md
- docs/DAK_CAPABILITY_LEDGER_V1.md
- docs/DAK_COMPONENT_FABRIC_V1.md
- docs/DAK_COMPUTE_FABRIC_V1.md
- docs/DAK_CORE_HARDENING_RELEASE_PLAN_V1.md
- docs/DAK_EXECUTION_FABRIC_V1.md
- docs/DAK_GAME_RUNTIME_ARCHITECTURE_V2.md
- docs/DAK_GAMING_SYSTEM_ARCHITECTURE_V1.md
- docs/DAK_GPU_TALENT_FABRIC_V1.md
- docs/DAK_KERNEL_ARCHITECTURE_V2.md
- docs/DAK_LANGUAGE_AND_EXECUTION_ARCHITECTURE_V1.md
- docs/DAK_PLATFORM_FABRIC_V1.md
- docs/DAK_SYSTEM_ATLAS_V1.md
- docs/DAK_SYSTEM_FABRIC_V1.md
- docs/DAK_TIER_13_REAPER_IMPLEMENTATION_V1.md
- docs/DELIVERY_OPERATIONS_FABRIC_V1.md
- docs/DESKTOP_AND_DAKBOOT_ARCHITECTURE_V1.md
- docs/DESKTOP_POLICY_ARCHITECTURE.md
- docs/DESKTOP_SHELL_ARCHITECTURE_V1.md
- docs/DOUBLE_HYPER_GPU_FABRIC_V1.md
- docs/DUCK_APPLICATION_RELEASE_MATRIX_V1.md
- docs/DUCK_INSTALLER_STORAGE_RELEASE_GATES.md
- docs/DUCK_POLYGLOT_IMPLEMENTATION_PLAN_V2.md
- docs/ECOSYSTEM_AUTOMATION_CONTRACT_V1.md
- docs/ECOSYSTEM_CONSOLIDATION_PLAN.md
- docs/ENGINEERING_GOVERNANCE_V1.md
- docs/EVOLUTION_ATLAS_2026-12-13.md
- docs/FOUNDATION_ARCHITECTURE.md
- docs/FULL_SYSTEM_IMPLEMENTATION_PLAN.md
- docs/GAMING_FEDERATION_CONTRACT.md
- docs/GITHUB_GOVERNANCE.md
- docs/GRAPHIC_RUNTIME_GAP_IMPLEMENTATION.md
- docs/GUI_FRAMEWORK_ARCHITECTURE.md
- docs/HYR_EDITOR_DUCK_HOST_CONTRACT_V1.md
- docs/IMPLEMENTATION_GAP_AUDIT_2026-11-25.md
- docs/IMPLEMENTATION_GAP_MATRIX_V1.md
- docs/IMPLEMENTATION_ROADMAP.md
- docs/IMPLEMENTATION_STATUS.md
- docs/IMPLEMENTATION_STATUS_MATRIX_V1.md
- docs/INFORMATION_ARCHITECTURE.md
- docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md
- docs/IVAN_VHS_VELOCITY_FABRIC.md
- docs/IVHS_ECOSYSTEM_RELEASE_GOVERNANCE.md
- docs/IVHS_RELEASE_CONTRACT_V1.md
- docs/LANGUAGE_QUALITY.md
- docs/LICENSING_STATUS.md
- docs/MARKDOWN_AND_ROADMAP_EXECUTION_PLAN.md
- docs/MATHEMATICAL_FORMALIZATION_ATLAS.md
- docs/MODULAR_DRIVER_FABRIC_V1.md
- docs/MORA_NATIVE_DESKTOP_IMPLEMENTATION_V1.md
- docs/MORA_SYSTEM_ATLAS_V1.md
- docs/MORA_SYSTEM_FABRIC_V1.md
- docs/NATIVE_PROJECT_APPLICATIONS.md
- docs/NATIVE_TRANSITION_ARCHITECTURE.md
- docs/NEURAL_SYSTEM_CONTRACT.md
- docs/NEXUS_ARCHITECTURE_V1.md
- docs/OFFLINE_AI_FABRIC_V1.md
- docs/POLYGLOT_FABRIC.md
- docs/PRIVILEGED_UTILITY_ARCHITECTURE.md
- docs/PROCESSOR_CONTROL_PLANE.md
- docs/PROJECT_ATLAS.md
- docs/PROJECT_EVOLUTION_LADDER.md
- docs/PROJECT_HIERARCHY_AND_REFERENCE_MODEL.md
- docs/PROJECT_LADDER.md
- docs/QUALITY_AND_CLARITY_ASSURANCE.md
- docs/REAPER_DRIVEN_DAK_SHELL_ROADMAP.md
- docs/REAPER_FIRST_ARCHITECTURE_V1.md
- docs/RELEASE_EDITION.md
- docs/RELEASE_EVIDENCE_CONTRACT_V1.md
- docs/RELEASE_NOTES.md
- docs/RELEASE_ROADMAP_AI.md
- docs/RELEASE_TRUST.md
- docs/REORG_PLAN.md
- docs/REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md
- docs/REPOSITORY_REORGANIZATION_PLAN.md
- docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md
- docs/ROADMAP.md
- docs/RUNTIME_CAPABILITY_COMPLETION_V1.md
- docs/SCREENSHOT_ATLAS.md
- docs/SECURITY_ARCHITECTURE.md
- docs/SYSTEM_ATLAS_V1.md
- docs/SYSTEM_CAPABILITY_PROFILE.md
- docs/SYSTEM_FABRIC_V1.md
- docs/SYSTEM_IMPLEMENTATION_PROGRESS.md
- docs/TECHNICAL_ATLAS_VISUAL_SYSTEM_V1.md
- docs/THIRTEEN_WAVES_IMPLEMENTATION.md
- docs/UNIVERSAL_NATIVE_DRIVER_ARCHITECTURE.md
- docs/VANTA_DAK_SEARCH_ARCHITECTURE_V1.md
- docs/VISUAL_HELP_ATLAS.md
- docs/VISUAL_IMPLEMENTATION_2027.md
- docs/architecture/CORE_FUNCTION_ARCHITECTURE.md
- docs/architecture/DAK_ANTHEM_MOBILE_RUNTIME_IMPLEMENTATION.md
- docs/clusters/project-overview.md
- docs/control-center/system-atlas.rpr
- docs/control-center/system-atlas.v1.json
- docs/control-center/system_graph_contract.rpr
- docs/control-center/test_system_graph_contract.rpr
- docs/design-system/VISUAL_QUALITY_STANDARD_V2.md
- docs/design-system/ivan-vhs-project-profile.v1.json
- docs/engineering/CHANGE_PLAN_IMPLEMENTATION_V1.md
- docs/engineering/next10/2026-12-04-backend-domain-contract-consolidation.md
- docs/engineering/next10/dak-128-level-address-fabric.md
- docs/engineering/next10/dak-execution-fabric.md
- docs/engineering/next10/dak-reaper-extended-kernel-contracts.md
- docs/engineering/next10/system-fabric.md
- docs/governance/UTKA_INTELLECTUAL_PROPERTY_PARTNERSHIP_STANDARD.md
- docs/handbook/ARCHITECTURE_MAP.md
- docs/handbook/QUALITY_AND_COMPLETION.md
- docs/markdown-implementation-index-2026-12-30.json
- docs/nextgen-rollout-2026-12-19/nextgen/CROSS_REPOSITORY_CONTRACTS.md
- docs/nextgen-rollout-2026-12-19/nextgen/ROADMAP.md
- docs/nextgen-rollout-2026-12-19/tests/test_ecosystem_contracts.rpr
- docs/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.rpr
- docs/project-atlas/atlas.json
- docs/reaper-heritage/DAK_DESKTOP_BOOT_CONTRACTS_V1.md
- docs/reaper-heritage/DAK_SYSTEM_SERVICE_CONTRACTS.md
- docs/reaper-heritage/REAPER_PROCESSOR_CONTROL_PLANE.md
- docs/runtime/DUCK_RUNTIME_CAPABILITY_COMPLETION_V1.md
- docs/screenshot-atlas/README.md
- docs/screenshot-atlas/catalog.json
- docs/screenshot-atlas/latest.json
- docs/superpowers/plans/2026-11-25-dak-system-services.md
- docs/superpowers/plans/2026-11-25-ecosystem-cloud.md
- docs/superpowers/plans/2026-11-25-supabase-ecosystem.md
- docs/superpowers/plans/2026-11-26-documentation-rebaseline.md
- docs/superpowers/plans/2026-11-29-pno-independent-approval.md
- docs/superpowers/plans/2026-12-01-github-ecosystem-monolithization.md
- docs/superpowers/plans/2026-12-08-dak-system-bridge-v1.md
- docs/superpowers/plans/2026-12-09-aether2x-power-core.md
- docs/superpowers/plans/2026-12-10-dak-execution-fabric.md
- docs/superpowers/plans/2026-12-10-dak-gpu-render-compute.md
- docs/superpowers/plans/2026-12-13-infernal-foundations.md
- docs/superpowers/plans/2026-12-19-dak-reproducible-build.md
- docs/superpowers/plans/2026-12-21-ui-foundry-renderer.md
- docs/superpowers/plans/2026-12-22-bav-ecosystem.md
- docs/superpowers/plans/2026-12-30-reaper-only-hyper-kinetic-dak.md
- docs/superpowers/specs/2026-12-10-dak-execution-fabric-design.md
- docs/visual-atlas/IDENTITY.md
- docs/visual-atlas/POROG_GRAPHIC_SCHOOL_V1.md

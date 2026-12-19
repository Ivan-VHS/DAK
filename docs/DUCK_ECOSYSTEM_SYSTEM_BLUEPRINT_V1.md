# Duck system and Ivan-VHS ecosystem blueprint v1

**Status:** normative integration blueprint; implementation and release qualification remain staged  
**Product:** Duck  
**GitHub source repository:** `Ivan-VHS/DAK`  
**Inventory observation:** 2026-12-19  
**Owners:** subsystem owners listed below; Duck integration authority remains this repository

> This blueprint consolidates existing architecture and contracts. It does not replace subsystem specifications, promote planned capabilities to implemented status, or make every repository a runtime dependency of Duck.

## 1. Purpose and scope

This is the top-level map for the complete engineering path: repositories, GitHub governance, game engine, boot and kernel, runtime and ABI, uptime and health, intermediate representation, system services, system applications, launchable applications, builds, releases, websites and staged updates.

The canonical product name is **Duck**. `DAK` is the GitHub repository name and remains in historical/API identifiers where changing it would break compatibility. New user-facing OS references use Duck, not alternative spellings.

The system is built as cooperating repositories with explicit contracts. A repository contributes only the capability it owns. Shared source trees, implicit peer imports, hidden network access and duplicated domain engines are not integration mechanisms.

## 2. Repository and GitHub map

The live federation allow-list is `SAM/.github/federation-repos.json`. At this observation it names ten repositories, all with `main` as the target branch. The machine-readable ownership map is [`.architecture/duck-ecosystem.v1.json`](../.architecture/duck-ecosystem.v1.json); its shape is defined by [the JSON Schema](../.architecture/duck-ecosystem.v1.schema.json).

| Repository | Canonical domain | Contribution to the wider system | Boundary |
|---|---|---|---|
| [DAK](https://github.com/Ivan-VHS/DAK) | Duck OS, kernel, public OS contracts, Mora, system applications, game-runtime integration | Owns OS architecture, boot/kernel implementation, DABI64 contracts, manifests, service boundaries and system integration | A host desktop, browser preview or policy document is not a kernel capability |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Programming language, compiler, semantic model, IR and policy | Owns source semantics, FlowIR, VHS-IR, compiler, target code generation and declarative OS/game policy | Does not own Duck kernel mechanisms or grant host/kernel privileges |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Native processor/hardware evidence and bounded native mechanisms | Supplies read-only hardware profiles, measurement evidence and qualified low-level adapters | A reported CPU feature or simulated MMIO/DMA fixture is not executed hardware support |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device and driver-package inspection | Supplies local device facts, package metadata and provenance-aware inspection evidence | Does not install/load drivers, flash firmware or declare an inspected package safe |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Audio generation and DSP | Sole owner of audio-domain implementation, offline rendering, DSP and audio project formats | No duplicate audio engine in Duck, Reaper, Pytyliki or other repositories; real-time device support requires separate evidence |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical research and K3 computational evidence | Supplies explicitly versioned mathematical definitions, reference vectors and finite computational evidence | Tests and finite computations are not proofs; Kaskad owns its axioms, claims and proof state |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Decision archive, YNI federation language, .ynq data language and Nexus application/query layer | Provides typed decision references, declared federation graphs and domain query artifacts | YNI, .ynq and Reaper/Nexus are distinct languages and execution models |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | Local-first RIFT state, reminders and recovery | Provides typed task/context records, deterministic projections and recovery/outbox receipts | Data exchange does not authorize task execution, hidden polling or implicit synchronization |
| [SAM](https://github.com/Ivan-VHS/SAM) | GitHub merge policy and queue orchestration | Owns cross-repository merge eligibility, queue planning and the GitHub auto-merge request adapter | Requests auto-merge only after gates; it does not bypass reviews, checks or repository rules |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Independent Karate handbook and learning system | Participates in publisher-level GitHub governance and shared build/documentation conventions | Remains a separate product; no Duck kernel, runtime or game-engine dependency |

### 2.1 Integration edges

- **Reaper → Duck:** versioned OS/game policy and the Duck target backend through DABI64. Reaper source is not privileged execution.
- **Pytyliki → Duck:** hardware evidence and explicit native mechanisms through C ABI / DABI64-compatible contracts. Hardware claims require target evidence.
- **OPlague → Duck / MEMENTO:** user-selected read-only device findings may be represented as evidence or attention records; no automatic driver action.
- **VentuSample → Duck / Mora:** user-initiated app/session handoff to the one audio product. DSP and audio state stay owned by VentuSample.
- **MEMENTO ↔ Mora:** user-selected RIFT records and recovery receipts through versioned adapters; no silent state mutation.
- **Kaskad → other repositories:** cited, versioned research artifacts or reference vectors only where a concrete algorithm requires them. The Kaskad claim registry remains authoritative.
- **Ynifed ↔ ecosystem:** typed repository/decision references through explicit contracts. Its data-language and archive semantics are not imported as kernel runtime.
- **SAM → all allow-listed repositories:** read metadata and request auto-merge according to the policy gate; it is not a product runtime dependency.
- **Kungen:** separate repository lifecycle. Its inclusion in the GitHub fleet does not imply runtime coupling to Duck.

A peer integration is operational only when the owner-side export and consumer-side adapter exist, both validate the same schema, exact revisions are pinned, and positive, negative, boundary and unknown/null cases pass. A map entry or a declared mesh edge alone is **specified**, not **runtime-certified**.

## 3. Architectural stack

The intended execution path is:

```text
Firmware / Limine / DuckBoot
        |
        v
Boot contract validation and early platform setup
        |
        v
Duck kernel (freestanding native mechanisms)
  CPU + interrupts + memory + scheduler + process authority
  DABI64 syscall boundary + capability/resource ledger
        |
        v
User-mode runtime and supervised system services
  process lifecycle, IPC, VFS, device brokers, network,
  graphics, audio, package/update and health services
        |
        v
Mora — one primary desktop and session shell
  system applications + utilities + user-installed applications
  project workbenches through versioned manifests
        |
        v
Web sites, project workbenches and launchable applications
  only through their declared host/runtime targets
```

The stack is a dependency order, not a status claim. The existing full-system roadmap remains the subsystem-level maturity authority: ` .architecture/full-system-roadmap.v1.json` (without the leading space in the path). It currently distinguishes native partial, policy-only, host-only and planned work. Do not collapse those states.

### 3.1 Boot and kernel

Duck kernel implementation belongs in the DAK repository's freestanding kernel/foundation tree. Native privileged mechanisms are implemented in C11 and x86-64 assembly; C17 game/runtime libraries remain user-space/host libraries unless explicitly qualified for another target.

Kernel responsibility includes:
- firmware/boot handoff validation and early platform ownership;
- physical and virtual memory, page tables and address spaces;
- CPU/per-CPU state, interrupts, timers and scheduling;
- process/thread identity, context switching and user-mode entry;
- DABI64 syscalls, opaque object handles and safe user-memory copying;
- capability issuance, delegation, accounting, expiry and revocation;
- device ownership, driver isolation, IRQ and DMA/IOMMU boundaries;
- bounded IPC, service supervision, VFS/storage and system recovery epochs.

The kernel remains game-agnostic. It offers generic CPU, memory, timing, process, device, IPC and graphics/audio service mechanisms; game policy does not become a kernel-specific scheduler or device privilege.

**Current maturity:** Duck has a Stage-1 experimental x86-64 boot path, early memory/boot structures, a capability-ledger foundation and other partially tested native contracts. The current README and `.architecture/full-system-roadmap.v1.json` explicitly do not claim a complete process kernel, full page-table lifecycle, user-mode syscall dispatcher, persistent VFS, complete device enumeration, network stack, driver loader or complete graphics stack. A host-side Mora desktop is not a kernel desktop session.

### 3.2 ABI, process runtime and services

DABI64 is the versioned 64-bit application/system-call boundary. Every request must carry a version and bounded size; user pointers/offsets are validated against the caller's address space; handles bind to process and object generations; capabilities and quotas are checked before effects; reservations commit or abort atomically.

The runtime is split by trust boundary:
1. freestanding kernel mechanisms;
2. user-mode process entry and language/runtime support;
3. supervised system services;
4. application frameworks and product applications.

Reaper owns the language and the Duck code-generation target. A Reaper-built program is launchable only if the selected backend, ELF/object format, relocation model, DABI64 ABI, runtime profile and capabilities are all supported by the exact target. Reference-runtime execution does not imply freestanding Duck execution.

System services have explicit lifecycle states: `declared`, `starting`, `ready`, `degraded`, `stopping`, `stopped`, `failed`. Readiness is a service contract, not merely a running PID. Restarts advance a generation and invalidate old endpoints/handles. Dependency cycles, restart budgets, queue limits and shutdown behavior are explicit.

### 3.3 Uptime, clocks and health

Uptime must be measured from a monotonic clock, never by subtracting wall-clock timestamps. Define separate values:
- **boot uptime:** monotonic elapsed time since the current boot epoch;
- **service uptime:** elapsed time since the current service generation reached `ready`;
- **process lifetime:** elapsed time since a process generation started;
- **availability:** time in the declared ready state divided by the observation interval, with degraded/unknown intervals reported separately.

Every boot generates a new boot identifier/epoch. Monotonic counters may reset across reboot; persistent logs therefore pair timestamps with boot ID, sequence and clock-source metadata. Wall time is display/correlation metadata and must not drive scheduler deadlines or duration accounting.

Health observations include boot milestones, clock source/resolution, scheduler heartbeat, service readiness, restart count, queue/backpressure state, memory pressure, device health and last successful self-check. Missing telemetry is **unknown**, not healthy. A monitor can alert or recommend; recovery actions must pass the owning service/kernel capability gate. No current uptime/SLO claim is made until the timer source, health sampler, persistence and target test are implemented.

## 4. Intermediate representation and execution

Reaper owns the language frontends and semantic model. The ecosystem's canonical successor executable representation is **VHS-IR v2** (`vhs.ir.v2`); Pytyliki owns the native verifier/host boundary described by that contract. This is a staged migration, not a destructive replacement of existing IRs.

The required path is:

```text
.rpr / .ka / peer-language source
  -> language-owned frontend and semantic model
  -> typed semantic bridge with source map
  -> VHS-IR v2 producer
  -> structural + type + CFG/dominance + effect
     + ownership/lifetime + ABI verifier
  -> canonical optimization and target feature checks
  -> reference interpreter OR native lowering/link
  -> exact target runtime and execution evidence
```

Rules:
- Keep each language's grammar, type rules, evaluation order, exception, memory and concurrency semantics.
- Never force every language into a universal AST or reinterpret unsupported operations as a nearby opcode.
- No backend consumes unverified IR.
- Effects describe possible actions; separately granted capabilities authorize them.
- Unknown opcodes, unsupported target features, invalid ownership and ambiguous ABI layouts fail closed.
- Parsing, schema validation, verification, interpretation, code generation, linking and successful execution are separate maturity states.
- Legacy `vhs.ir.v1`, `reaper.ir.v1`, Python VM bytecode, SemanticIR, Typed IR and backend IR keep their current meanings until an explicit, tested adapter replaces each use.

For Duck, the target tuple includes architecture, object format, data layout, DABI64 version, runtime ABI, syscall set, capability model and required kernel/service generation. IR validity alone does not prove that a Duck executable can launch.

## 5. Game engine and launch architecture

### 5.1 Ownership

- **DAK/Duck owns** the public game-engine command contracts, bounded world model, deterministic simulation host core, game session/service integration and Mora-facing library/launch surfaces.
- **Reaper owns** game/application policy, command validation and source-language/game tooling. It cannot mutate processes, GPU/audio devices or kernel state directly.
- **Pytyliki owns** hardware/privileged native mechanisms: scheduling primitives, memory pinning, DMA/IOMMU, interrupt/device adapters and performance evidence.
- **VentuSample owns all audio/DSP implementation.** Duck game code emits versioned audio intents or calls a qualified audio service; it does not embed a second audio engine.
- **Mora owns** game discovery, user controls, sessions and launch presentation; it does not own simulation or privileged execution.

### 5.2 Current engine slice

The existing `dak.game-engine-core/v1` is a bounded C17 host/user-space foundation: deterministic fixed-step 2D world/ECS state, fixed-point values, generation-safe handles, bounded input/event queues, render snapshots and audio-cue intents. Its digest is a repeatability fingerprint, not a cryptographic attestation. It does not run inside the Stage-1 kernel.

The contract's own maturity note says native CTest, sanitizer and Reaper CI evidence are pending. Do not call the general game engine complete until each declared subsystem has implementation, tests, resource ownership, failure behavior and target evidence.

### 5.3 Engine growth order

1. Stable scene hierarchy, command batches and rollback-safe world mutation.
2. Deterministic broad-phase collision and fixed-point physics with replay fixtures.
3. Generation-bound resource handles, game-package manifests, asset streaming, cancellation and backpressure.
4. Cameras, render graph, materials, textures, shaders and a host renderer contract.
5. Qualified graphics provider and presentation feedback; measured device-specific frame timing.
6. Controller/input routing and VentuSample-owned audio service integration.
7. Replay journal, state-diff diagnostics, rollback and network-session contracts.
8. Mora game library, install/update/remove and launch/session supervision.
9. Compatibility runtime only with a declared title/ABI matrix, sandbox, publisher and anti-cheat qualification.
10. Reproducible hardware qualification, failure injection and latency distributions.

Each stage depends on generic platform services. Do not add game-specific privileged kernel paths.

### 5.4 Existing game work requiring reconciliation

The current DAK open-work set contains overlapping and stacked branches. Relevant examples:
- [DAK #655](https://github.com/Ivan-VHS/DAK/pull/655) — Ivan/Mora deterministic combat and replay;
- [DAK #651](https://github.com/Ivan-VHS/DAK/pull/651) — Ivan/Mora cinematic combat;
- [DAK #667](https://github.com/Ivan-VHS/DAK/pull/667) — Potreby render/animation bridge;
- [DAK #657](https://github.com/Ivan-VHS/DAK/pull/657) — round director;
- [DAK #662](https://github.com/Ivan-VHS/DAK/pull/662) and [#663](https://github.com/Ivan-VHS/DAK/pull/663) — separate Arcade1B/arcade game surfaces;
- [DAK #617](https://github.com/Ivan-VHS/DAK/pull/617) and its stacked scheduler fix [#672](https://github.com/Ivan-VHS/DAK/pull/672).

These are open PRs, not proof of mainline integration. The current Potreby acceptance roster is **Ivan and Mora only**; PRs proposing an expanded roster must be reconciled before acceptance. Branches must be integrated in dependency order and re-tested on their exact final head SHA.

## 6. System applications, Mora and launchable applications

Mora is Duck's single primary desktop/session shell. It owns workspace presentation, navigation, windows, settings, application discovery, notifications and user-facing health. It does not own kernel mechanisms or duplicate product functionality.

First-party system apps are separate user-space clients of system services:
- Files and storage browser;
- Settings and device configuration;
- System monitor, logs and uptime/health;
- Package manager and update/recovery centre;
- Network and connectivity;
- Security and permissions;
- Backup and restore;
- Terminal and developer tools;
- Game library / Illidia launch surface;
- Help, diagnostics and accessibility.

These are target product families, not a claim all are already native. Each app must be assigned one owner, one launch manifest, one runtime/ABI target, required capabilities, data schema, lifecycle, failure and recovery behavior, tests and packaging contract. Do not duplicate the same system app in multiple shell trees.

Launch authorization follows this order:

```text
user action -> signed/validated package and app manifest
 -> compatible target + ABI + runtime check
 -> capability request and policy decision
 -> process/service supervisor admission
 -> launch and readiness handshake
 -> exit/crash receipt and recovery policy
```

The app catalogue may contain web, host-native, Duck-native, game and workbench entries, but their execution kinds must be explicit. A website link is not a native launcher. A host executable is not a Duck-native executable. A manifest/catalogue entry is not proof that the target exists.

## 7. Websites, workbenches and published surfaces

Websites are product/documentation delivery surfaces, generally static or separately hosted. Each site has an owning repository, source directory, build workflow, output artifact, URL/domain policy and publication check. The website may explain or control a product, but it cannot imply a kernel feature or local executable launch unless an authenticated, explicit host bridge exists.

Workbench and desktop executables are separate delivery targets. A release must say whether it runs on Windows/Linux/macOS host, inside a browser, or natively under Duck. Preserve the existing owners' build stacks and project-specific release rules; do not convert every project into a Duck kernel component.

## 8. Build, artifact and release chain

Every target has a reproducible pipeline:

1. **Source identity:** repository, branch/tag, exact commit SHA, submodule/dependency pins and license/provenance inventory.
2. **Configure:** declared toolchain, compiler version, target triple, feature flags and dependency lock.
3. **Compile:** target-specific source compilation with strict warnings/static checks.
4. **Test:** unit, contract, negative/boundary, sanitizers, deterministic replay and cross-component conformance as applicable.
5. **Package:** explicit artifact contents, runtime dependencies, metadata, manifest and checksums.
6. **Sign:** publisher identity and signature verification where release policy requires it.
7. **Publish:** draft/review or tagged release according to the owning repository.
8. **Install/upgrade:** staged install, health check, durable update receipt and rollback path.
9. **Evidence:** preserve source SHA, workflow run, test reports, artifact digest, target tuple and release URL.

A successful configure/build is not a successful test. A test on a host target is not kernel boot proof. An artifact upload is not a public release. A draft release is not a published release.

## 9. GitHub commit and automation policy

The ten-repository allow-list is maintained in SAM, while each repository remains the authority for its own source, CI, rulesets and releases.

Commit and PR automation must:
- bind every task to `task_id`, repository, exact base SHA, allowed paths, acceptance tests and resource budget;
- use a feature branch; never write an unreviewed multi-repository patch directly to `main`;
- produce a patch proposal with changed paths, API/schema impact, tests actually run, dependency/license changes and unresolved risks;
- reject stale-base, out-of-scope, conflicting or evidence-free proposals;
- run validators against the exact PR head, not against a previous commit;
- require human review for kernel, privilege, ABI, IR semantics, security policy, workflows, package signing and release changes;
- request GitHub auto-merge only after all repository-specific checks/approvals/thread rules pass;
- never bypass a ruleset, force-push, erase history, commit credentials or interpret missing checks as success.

SAM is the merge control plane; no second ecosystem-wide merge controller is created here. The currently observed SAM repository has auto-merge enabled, but its README reports that `main` was not protected and the active SAM ruleset had no rules at its last verified observation. Desired-state JSON does not prove remote protection. Remote rulesets must be checked independently and configured deliberately.

## 10. Staged implementation and update sequence

| Stage | Scope | Exit gate |
|---|---|---|
| 0 — Inventory and freeze | Reconcile repo ownership, open PRs, exact SHAs, current CI and canonical files | One dated inventory; no ambiguous domain owner |
| 1 — Contracts | Freeze repository map, DABI64/IR/API versions, app manifests, game command contract and build evidence vocabulary | Schemas validate; compatibility and negative tests exist |
| 2 — Leaf implementations | Complete Reaper IR adapters, Pytyliki mechanisms/evidence, VentuSample audio ownership, OPlague inspection and peer export/consumer adapters | Each owner passes its native test suite and publishes versioned artifacts |
| 3 — Kernel vertical slice | Boot, memory, interrupts/timer, scheduler, process identity, Ring 3 and one DABI64 syscall path | QEMU/native tests on exact SHA; user-copy/capability/negative tests pass |
| 4 — Userland/runtime | ELF loader, runtime start, service supervisor, IPC, VFS, durable profile and health/uptime source | One supervised user process and one service start, communicate, fail and restart correctly |
| 5 — Mora and applications | Native compositor/session, system apps, manifests, package manager and game launcher | Boot-to-Mora in target VM/hardware; every launch entry has actual target evidence |
| 6 — Game and media | Deterministic engine modules, renderer/input, VentuSample audio adapter, replay and game sessions | Repeatable gameplay, resource/backpressure/failure tests and hardware telemetry |
| 7 — Release and updates | Install media, signed packages, update rings, health gate and rollback | Upgrade and rollback tests pass under interruption/failure injection |
| 8 — Fleet maintenance | Cross-repo staged adoption, dependency updates and recurring CI health review | SAM eligibility and per-repository acceptance gates pass; receipts are retained |

Updates move through **canary → limited cohort → broad cohort → stable**. A cohort advances only after boot, service, application and data-health checks pass. On boot failure, missing critical services, integrity mismatch, unacceptable crash/restart rate or failed migration, stop rollout and revert to the last known-good artifact. A rollback must not silently downgrade user data; schema migrations need expand/migrate/contract or a tested restore receipt.

## 11. Evidence vocabulary and acceptance

Every feature/adapter/release records one of these states:
- `proposed` — recommendation or draft;
- `specified` — normative contract exists;
- `implemented` — code path exists;
- `tested` — exact tests passed on a recorded commit/target;
- `integrated` — producer and consumer passed cross-boundary conformance;
- `release_verified` — signed/published artifact installed and exercised on the declared target.

A later status implies the earlier evidence exists. A README statement, diagram, mockup, empty workflow, schema or passing schema-only test cannot promote runtime maturity.

The Duck system is accepted as a usable native OS only after a clean, repeatable boot enters a supervised user session, launches a real user-mode app through DABI64, uses persistent storage, exercises device/graphics/input paths, reports trustworthy uptime/health and completes an interrupted update/rollback test. Each component must still meet its own security, compatibility and reliability gates.

## 12. Canonical implementation sources

- [Full native OS roadmap](../.architecture/full-system-roadmap.v1.json)
- [Kernel architecture v2](DAK_KERNEL_ARCHITECTURE_V2.md)
- [Game engine core v1](DAK_GAME_ENGINE_CORE_V1.md)
- [Game runtime target architecture v2](../.architecture/game-runtime.v2.json)
- [Cross-repository application/ownership matrix](DOCUMENTATION_APPLICATION_MATRIX_V1.md)
- [Ecosystem automation contract](ECOSYSTEM_AUTOMATION_CONTRACT_V1.md)
- [Reaper VHS-IR v2 unified execution](https://github.com/Ivan-VHS/Reaper/blob/main/docs/VHS_IR_V2_UNIFIED_EXECUTION.md)
- [SAM polyglot architecture](https://github.com/Ivan-VHS/SAM/blob/main/docs/POLYGLOT_ARCHITECTURE.md)
- [SAM live fleet allow-list](https://github.com/Ivan-VHS/SAM/blob/main/.github/federation-repos.json)
- [MEMENTO peer contract and maturity](https://github.com/Ivan-VHS/MEMENTO/blob/main/federation/ivan-vhs-ecosystem-mesh-peer.v1.json)

This blueprint is the integration index. The subsystem owners' specifications, implementations, tests and pinned release artifacts remain authoritative for their own domains.

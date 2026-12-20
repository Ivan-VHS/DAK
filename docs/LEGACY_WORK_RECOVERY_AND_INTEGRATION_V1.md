# Legacy work recovery and integration map v1

**Status:** historical-work recovery register / migration specification  
**Destination:** `Ivan-VHS/DAK` and the current Ivan-VHS ten-repository portfolio  
**Source of this register:** prior ChatGPT conversation context, saved project notes and currently verifiable repository state  
**Important:** this register recovers authored concepts and specifications. It does not claim that missing historical source code has already been imported or that every design idea was fully specified in the surviving context.

## 1. Purpose
> **Internal provenance only:** this document records historical source references for migration audit. Historical labels are not active application, product, executable, command or module names. The current app names and canonical owner map are defined in [SAMBU Experimental Lab](../workbench/experimental-lab/README.md).


A large body of earlier work was developed in conversation: project architectures, feature catalogues, compiler/runtime designs, OS components, visual systems, game systems, utilities, security concepts, sample-generation tools and product concepts. The target is not to recreate the old repository names as a second ecosystem. The target is to **retain every distinct capability, move it to one canonical owner, reconcile it with current code, and implement it under the current contracts and evidence rules**.

The migration is a semantic port, not a blind copy:

1. Recover the idea, requirements, constraints and any surviving implementation notes.
2. Assign one canonical owner from the current ten repositories.
3. Compare it with current source, tests, contracts, manifests and open PRs.
4. Reuse or extend existing implementation where it already exists.
5. Re-specify stale designs against current APIs and runtime boundaries.
6. Keep unclear ideas in the recovery queue; do not invent their missing behavior.
7. Promote maturity only after source, tests and CI provide evidence.

## 2. Current canonical portfolio and ownership

| Repository | Canonical ownership | Legacy work to absorb |
|---|---|---|
| [DAK](https://github.com/Ivan-VHS/DAK) | OS foundation, x86_64 boot/kernel, DABI64, native services, Mora, application platform, desktop/mobile shells, system integration, games and host compatibility | NUN, NUNLauncher, SAMBU workbench concepts, CO integration surfaces, BlopScore/Mora hardware panel, OS shell, DuckBridge/DAKBridge, Illidia, Potreby, wardrobe/virtual try-on |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Programming language, parser/semantic core, compiler, IR, Python reference runtime, partial native C17 path, IDE, LSP/DAP, diagnostics and policy contracts | ReaperCripple, compiler R7–R14, Reaper language/IDE concepts, system-policy and contract catalogues |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | C11/Win32/CLI systems toolkit, diagnostics, bounded measurement, host inspection and native utility programs | ToolNG, Kloz utility concepts where applicable, SaintSI C11 components, BlopScore measurement tools, P7–P14 and the large systems-utility catalogue |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only package, driver, device and evidence inspection; source/provenance and compatibility evidence | O7–O14 and the relevant inspection portions of older system-tool concepts |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | The **only** portfolio owner for audio, DSP, sampling, sample packs, stems and audio plugins | CineForge, Jungelist-Massive catalogue, V7–V14, 66/133 audio-plugin concepts and all audio-only modules |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical/research corpus, notation, claims, proofs, counterexamples and computational evidence | Mathematical and formal-methods concepts after claim/proof ownership is confirmed |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Decision/archive and federation/data-language contracts, typed data exchange and Nexus integration boundaries | Cross-project archive/federation concepts that are data contracts rather than runtime or OS services |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | Local-first task/context records, RIFT contracts, lifecycle, persistence, recovery and projections | Memory, record, task, context and undo/recovery concepts |
| [SAM](https://github.com/Ivan-VHS/SAM) | Merge-policy evaluation, queue planning, GitHub/provider adapters, eligibility and audit receipts | Merge automation and delivery mediation; keep policy ownership here |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Karate-dō methodology, Kihon/Kata/Kumite curriculum, Maai/Zanshin, teaching materials and KUNGEN visual identity | Psycho-passport, CRIPPLE archetype, dojo identity, apparel/gear design language and KUNGEN product concepts |

DAK remains the platform integration owner; it does not absorb specialist code by copying whole peer repositories into kernel or shell directories. Keep peer histories and licenses intact, use pinned sources and versioned adapters, and keep host-side applications distinct from kernel capabilities.

## 3. Recovered legacy project lines

### SAMBU workbench identity and source-recovery boundary

The surviving project context describes SAMBU as **Experimental Alpha**. The merged DAK governance decision in [PR #77](https://github.com/Ivan-VHS/DAK/pull/77) explicitly classifies SAMBU as an internal workstream, not a separate repository in the current federation. Its canonical home is now restored at `workbench/experimental-lab/` with a README and a versioned owner manifest. Repository-name searches in the connected `Ivan-VHS` account returned no separate SAMBU repository; the current tree also contained no original internal source directory. This workbench scaffold is reconstructed from conversation context, the merged governance decision and the current ownership register; it is not a byte-for-byte source clone and does not claim old runtime behavior. Recover any remaining original source from an archive or historical commit before claiming source fidelity. SAMBU remains distinct from the current SAM merge-policy project.


| Historical line | Reconstructed intent from conversation notes | Canonical destination | Recovery decision |
|---|---|---|---|
| **SAMBU** | Experimental platform; historical status noted as Experimental Alpha | DAK workbench / experimental application platform | Recover concept and module inventory first. Do not confuse SAMBU with SAM's merge-policy engine. |
| **ToolNG** | Read-only diagnostics and hardware/system inspection | Pytyliki; DAK only hosts the application entry and contracts | Fold overlapping diagnostics into Pytyliki; retain read-only evidence semantics. |
| **ReaperCripple** | Host-tested core and Reaper tooling/compiler support | Reaper | Treat as historical Reaper implementation lineage; compare against current compiler, diagnostics, IDE and native C17 paths before reusing code. |
| **Kloz** | Core/system utilities concept | Pytyliki for host utilities; DAK for privileged/native OS responsibilities | Exact feature inventory is incomplete; recover before assigning individual tools. |
| **CO** | Common Objects / orchestration concepts | DAK ecosystem contracts; Reaper owns language-level typed policy | Separate shared data contracts from SAM's merge policy and from DAK privileged services. |
| **SaintSI** | Host-tested C11 core | DAK native foundation or Pytyliki, according to whether a component is OS substrate or host diagnostic tooling | Preserve C11 ABI and tests; no second generic core framework without a demonstrated gap. |
| **Klipot** | Security orchestration and evidence aggregation | DAK `projects/klipot/` | Already present in the current DAK tree with CLI, schemas, tests and explicit read-only boundaries. Extend it; do not re-create it. |
| **NUN** | Early x86_64 bring-up and kernel substrate | DAK kernel/boot/foundation | Migrate technical work and test evidence only. DAK is the canonical OS name; NUN is historical project lineage, not a second OS identity. |
| **NUNLauncher** | Boot, development and diagnostic launcher | DAK boot tools and Mora/native workbench | Reconcile with current boot menu, recovery and safe launch policy; do not turn a host launcher into kernel process capability. |
| **Fragile-Baby** | Historical project name survives; behavior is not sufficiently described in the available context | Unassigned recovery queue | Do not guess the domain or fabricate an implementation. Recover notes, source or artifacts first. |
| **Luci** | Historical project name survives; behavior is not sufficiently described in the available context | Unassigned recovery queue | Same treatment: preserve identity and recover evidence before mapping. |
| **Hellduck** | Historical project name survives; behavior is not sufficiently described in the available context | Unassigned recovery queue | Do not assume it is an antivirus or a DAK subsystem from the name alone. |
| **BlopScore** | Hardware/system console and measurements | Pytyliki measurement core; Mora Hardware Panel as the DAK presentation surface | Reuse existing host evidence and clearly label simulated, unavailable and live values. |
| **9circ** | Historical project name survives; detailed scope is not sufficiently described in the available context | Unassigned recovery queue; Kaskad only if its actual content is mathematical/research work | No speculative reassignment. |
| **Jungelist-Massive** | Massive Jungle Catalog Workstream, previously described as a seed repository | VentuSample | Preserve as a catalog/workstream for music, samples, loops and provenance. |
| **SAM** | Safe auto-merge policy, queue planning and provider mediation | SAM; DAK exposes an operator surface only | Already represented in the current DAK integration map. SAMBU remains separate. |
| **Potreby** | Fighting game for DAK, with Ivan and Mora as important playable fighters and a larger combat/runtime roadmap | DAK `projects/potreby/` | Active source is on the open DAK PR #659 branch `feat/potreby-canonical-game`; current PR body describes the 0.6.0 tactical combat slice. Do not overwrite it with a parallel reconstruction. |
| **CineForge** | Hollywood Stem & Sample Engine: cohesive sample packs, stems and cinematic source material | VentuSample | Audio ownership stays exclusively in VentuSample; keep pack/stem generation offline-first and provenance-aware. |

### Project states that are already evidenced

- DAK's current registry already includes Reaper, Pytyliki, OPlague and VentuSample as independently maintained peers with pinned revisions and explicit runtime boundaries.
- Klipot is implemented locally in DAK as a conservative, read-only security evidence aggregator. Its existing source and tests are the baseline.
- SAM has a current DAK integration note and owns merge-policy evaluation; its operator-facing integration is not permission to merge immediately or alter branch protections.
- Potreby is represented by open PR [#659](https://github.com/Ivan-VHS/DAK/pull/659). The PR is open, and its description explicitly distinguishes the native C++20 host path from the Reaper 60 Hz simulation and lists remaining release gates.

### Verified current-source matches and active adaptation changes

The following paths have been checked against current repository trees. Where a sibling PR is open, it is a proposed adoption package and is not yet part of that repository's `main`.

- **DAK / NUN lineage:** current boot/kernel work is in `boot/build-iso.sh`, `boot/limine.conf`, `kernel/boot/entry.c`, `foundation/boot_info.c`, and native kernel/boot tests. DAK's Reaper OS heritage import is tracked by `contracts/reaper-os-heritage-import.v1.json` and `docs/REAPER_OS_SOURCE_OWNERSHIP_AUDIT_V1.md`; the initial inventory records 95 source artifacts with provenance and DAK destinations. This is a staged source migration, not proof of a complete user-session OS.
- **NUNLauncher:** use `boot/render-loader-menu.sh`, `boot/test-loader-menu.sh`, `catalogs/boot-loaders.v1.json` and `catalogs/native-launchers.v1.json`. A host launcher is not the kernel process loader.
- **Wardrobe / virtual fitting:** Mora Belle already has `wardrobe` and `fit` entries in `catalogs/mora-belle-applications.v1.json`. Current scope is local clothing records and outfit guidance. Photo-based body reconstruction, virtual garment draping and fit prediction remain separate implementation gates.
- **Pytyliki Workbench:** File Integrity and Memory Insights are integrated into the native desktop application. The standalone comparator and former telemetry entry points have been removed; the new capability catalogue records 96 primary destinations, eight existing/partial capabilities and 88 disabled plans. The source, tests, CMake and UI are proposed in [Pytyliki PR #665](https://github.com/Ivan-VHS/Pytyliki/pull/665).
- **ReaperCripple / R7–R14:** Reaper has stable diagnostics in `reaper/diagnostic_catalog.py`, `reaper/diagnostics.py`, `reaper/language_service.py` and tests, including `RPR-E0013`. The lineage crosswalk is proposed in [Reaper PR #990](https://github.com/Ivan-VHS/Reaper/pull/990).
- **OPlague O7–O14:** current device/driver evidence is represented by `src/inventory/linux.rs`, `src/inventory/windows.rs`, `src/snapshot.rs`, `src/udrv.rs` and the device snapshot schema. The missing item-level O7–O14 definition is kept unresolved in [OPlague PR #534](https://github.com/Ivan-VHS/OPlague), not invented.
- **CineForge / Jungelist-Massive / V7–V14:** CineForge has source in `src/cineforge.cpp` and `src/cineforge.hpp`. VentuSample distinguishes 20 built-in plugins, 66 Audio Suite processors and 133 Quantum module identities. Jungelist-Massive remains a seed/catalogue recovery item; V7–V14 remains a stage-label reconciliation item. Their crosswalk is proposed in [VentuSample PR #500](https://github.com/Ivan-VHS/VentuSample/pull/500).
- **KUNGEN Psycho-passport / apparel:** current KUNGEN brand tokens and handbook remain canonical. The archetype dossier and 60 unofficial apparel concepts are proposed in [Kungen PR #110](https://github.com/Ivan-VHS/Kungen/pull/110); dossier values are authored design metadata, not clinical or psychometric results, and the apparel is not an official Nike collaboration or manufacturing-ready product.
- **Klipot:** current implementation is `projects/klipot/klipot/`, with CLI, schemas, tests and `projects/klipot/README.md`. Extend this source; do not build another security orchestrator.
- **SAM:** current owner repository is [SAM](https://github.com/Ivan-VHS/SAM); DAK's `projects/sam/README.md` defines its operator boundary. SAM does not issue immediate merges or change branch protection.
- **MEMENTO / RIFT:** implementation belongs to [MEMENTO](https://github.com/Ivan-VHS/MEMENTO), with `rift/`, `docs/RIFT_V2.md` and contract tests. DAK consumes its contracts instead of forking its lifecycle engine.
- **Ynifed:** archive, YNI and .ynq sources remain in [Ynifed](https://github.com/Ivan-VHS/Ynifed); keep its data/federation language distinct from Reaper and MEMENTO.
- **Kaskad:** mathematical claims, definitions, proofs and computational evidence remain owned by [Kaskad](https://github.com/Ivan-VHS/Kaskad); DAK/Pytyliki may consume bounded tools/evidence without becoming a second mathematical source of truth.

- **SAM / MoonTreach:** SAM's current `src/ts/speculative-queue.ts` provides deterministic prefix-build planning, while `src/ts/merge-gate.ts` owns eligibility. Predictive test-impact analysis remains an unverified follow-on, documented in [SAM PR #107](https://github.com/Ivan-VHS/SAM/pull/107).
- **Ynifed:** current archive, YNI, .ynq and Nexus lines are cross-mapped in [Ynifed PR #173](https://github.com/Ivan-VHS/Ynifed/pull/173).
- **MEMENTO / RIFT:** current RIFT domain, persistence, capsule and notification contract owners are cross-mapped in [MEMENTO PR #154](https://github.com/Ivan-VHS/MEMENTO/pull/154).
- **Kaskad / K3:** current mathematical source-of-truth, claim/proof evidence and consumer boundaries are cross-mapped in [Kaskad PR #418](https://github.com/Ivan-VHS/Kaskad/pull/418).

These matches distinguish **present in source**, **partial**, **candidate only**, **PR pending**, and **unresolved**. A new registry or PR link is not proof that an implementation has merged or passed CI.

## 4. Cross-project systems and feature families

### DAK platform and Mora

Recover and consolidate the earlier work on: x86_64 bootloader and kernel foundation; physical/virtual memory; DABI64; ELF object writer, loader and relocatable objects; Reaper toolchain integration; VFS, process, scheduler, syscall and service boundaries; native compositor/window manager; package/update/recovery services; Windows compatibility through approved DAKBridge backends; game launcher Illidia; device and hardware surfaces; application discovery; and desktop optimization.

The earlier Elbrus (E2K) work—VLIW packing, vectorization, cache alignment, fixed-point arithmetic, zero-copy DMA, CPU pinning and LTO—becomes an **optional architecture profile** with explicit toolchain and hardware validation. It must not destabilize the x86_64 baseline or be described as implemented without target evidence.

Mora remains the host/native desktop shell and application experience. Keep browser demos, host-native applications and kernel-owned sessions separately labelled. App concepts to reconcile with the current catalogue include Kavun (photo/gallery and consent-based visual search), Ka-bon (expenses/finance), Gloverty (automation and gestures), Illidia (game library/launcher), Unify (device/service surface), hardware monitoring and system settings.

### Reaper language and compiler

Recover the language grammar and `::` composition model, semantic core, AST/IR boundaries, Python reference runtime, C17 native subset, ELF/DABI64 output path, IDE, LSP/DAP, diagnostics registry and quick-fix system. Reaper remains spelled **Reaper**. The R7–R14 line is a cumulative compiler/IDE quality roadmap, not a reason to create a second compiler.

Keep supported syntax, reference-runtime semantics, native lowering, ABI support and OS privileges as separate capabilities. The native compiler must not be called complete until the conformance corpus and backend parity gates pass.

### Pytyliki Workbench — integrated system capabilities

The former utility catalogue is no longer an application family or a set of independent products. Its recoverable host-side behavior is routed into eight current application surfaces:

- **Process Observatory** — host health and process evidence.
- **File Integrity** — content comparison, selected file signatures, empty-file review, line endings, BOM and control-byte evidence.
- **Memory Insights** — CPU/RAM/swap sampling, pressure summaries, load and threshold alerts.
- **Runtime & Boot** — DAK/Mora owns kernel and boot authority; Pytyliki contributes only bounded host-side evidence.
- **IPC & Network Lab** — local IPC observation and bounded event-loop analysis.
- **Security Posture** — DAK/Reaper own policy and privileged capability boundaries.
- **Device & Storage Evidence** — OPlague owns device, driver and storage evidence.
- **System Events** — read-only system and filesystem observations.

The machine-readable destination map is `Ivan-VHS/Pytyliki/catalogs/workbench-capabilities.v1.json`: 96 new top-level capability IDs across eight surfaces, 8 source-backed existing/partial capabilities and 88 planned capabilities. Four additional nested actions are recorded separately. Planned entries remain disabled; the catalogue does not create executable commands.

The implemented File Integrity slice has a C11 read-only stream API, bounded file signature/text-marker inspection, empty-file reporting, a single native Workbench CLI and desktop actions. Memory Insights reuses the existing cross-platform CPU/RAM/swap telemetry engine through the same desktop application. Device, kernel, policy and offline-audio operations remain with OPlague, DAK, Reaper and VentuSample respectively.

No one-to-one historical command-name interface survives in the active app, CLI or catalogue. The implementation queue is driven by capability IDs, owning app, effect policy, source evidence and tests. Filesystem mutation, process control, namespace changes, driver actions, boot writes, compression output and executable loading remain unavailable until the owning application has an explicit contract and approval boundary.

R7–R14, O7–O14 and V7–V14 are now reconciled against current Reaper, OPlague and CRATE Studio source in their specialist review branches. Their stage maps are adaptations from surviving history, not verbatim reconstructions of missing original stage specifications.

### OPlague and Klipot security boundaries

Consolidate driver/package inspection and security evidence under OPlague and Klipot. The older 66-rule scanner/guard concepts are reconciled with the existing Beelzebul repository scanner and Klipot report intake rather than implemented as duplicate antivirus products.

Preserve the distinction between repository scanning, host-provider scanning, read-only inventory, quarantine, firewall mutation, kernel enforcement and behavioral sandboxing. The historical “666 guard levels” is a design catalogue, not a claim of 666 implemented enforcement layers. Unknown provider state must remain unknown; an unavailable scanner never means clean.

### VentuSample-only audio ownership

All audio-specific ideas go into VentuSample and nowhere else:
#### Completed source-ownership correction (review branches)

The bounded C11 signal-analysis and numeric genre-profile module formerly present in Pytyliki has now been ported into `Ivan-VHS/VentuSample` on `integration/legacy-audio-workstreams-2026-12` and removed from `integration/legacy-utility-catalog-2026-12` in Pytyliki. The VentuSample branch contains the namespaced source, focused tests, example and CMake target; the Pytyliki branch removes its former audio library, tests, example and stale audio CLI surface. The work is proposed through [VentuSample #500](https://github.com/Ivan-VHS/VentuSample/pull/500) and [Pytyliki #665](https://github.com/Ivan-VHS/Pytyliki/pull/665). Both are review branches; CI was queued/in progress at the time this record was updated, so no build-pass or merge is claimed.
 automatic sample generation, MPC-oriented chop workflows, sample-pack creation, CineForge stem extraction/generation, cohesive pack manifests, offline rendering, DSP, plugin hosting and the earlier 66/133 plugin catalogues. Jungelist-Massive is a catalog workstream here.

Earlier requests explicitly removed audio modules from all repositories except VentuSample. Therefore DAK, Reaper, Pytyliki, OPlague, Kaskad, Ynifed, MEMENTO, SAM and Kungen must not gain duplicate audio engines, plugin registries or DSP implementations. They may exchange metadata or launch an explicitly supported VentuSample workflow without taking audio ownership.

V7–V14 is the preserved VentuSample expansion line. It must be reconciled with the current audio architecture, offline-first behavior, format limits, DSP contracts and provenance/rights rules.

### Kungen, Psycho-passport and product identity

Kungen owns the martial-arts teaching system and the KUNGEN/CRIPPLE archetype visual identity: Psycho-passport, discipline/control/adaptability metrics, Maai, Kihon, Kata, Kumite, Zanshin, dojo methodology, profiles and curriculum. Keep historical karate, authored synthesis and fictional/visual archetype language clearly distinguished.

The KUNGEN visual grammar—graphite/black, white, signal yellow, Japanese calligraphy, industrial grids, monochrome photography, serial IDs and disciplined layouts—is a **Kungen-specific identity**, not a global replacement for every product palette.

The recent Nike/OEM clothing concepts (60 concept items across pants, belts, jackets, hoodies, tees and sneakers) and the wardrobe/virtual-fitting application are two related but distinct deliverables:
- apparel/product design identity and garment catalogues belong to Kungen as a design collection, subject to trademark/licensing review before any public OEM claim;
- the photo-based wardrobe, garment mockup and virtual try-on application belongs to DAK/Mora as an application;
- generated concept images are references, not manufacturing patterns, graded size charts or verified fit simulations.

### Games and shared contracts

Potreby remains DAK's fighting game. Preserve the existing 100-rule visual standard as a testable art/animation/HUD/asset pipeline contract. Keep fighter identity data separate from engine code; preserve deterministic frame timing and distinguish host renderer behavior from authoritative simulation.

The earlier proposed .NET 9 `Directory.Build.props` and `Ecosystem.Contracts` package (GamePhase, LoopModifiers, RunReport), unified Windows/Linux workflow and atomic JSON report sink is a historical cross-project integration proposal. Reconcile it with current repository languages and the current federation/contract graph before adopting it. It must not become an arbitrary new runtime dependency across C11, C17, Python, Qt and Reaper projects.

## 5. Shared design and engineering rules to carry forward

- **One owner per capability.** Shared use is through a versioned contract, not duplicate implementations.
- **Canonical names:** the operating system is named **DAK**; the programming language is **Reaper**. Historical identifiers are migrated intentionally, not by unsafe global text replacement.
- **No false maturity:** concept, specification, partial implementation, tested implementation and released capability are separate states.
- **Human-written code style:** clear domain names, small direct functions, explicit control flow, bounded inputs, defensive checks, concise useful comments and practical tests. The earlier `quack_guard`, `glide_flow` and `moon_care` principles are translated into ordinary code-review guidance, not artificial runtime frameworks.
- **Visual discipline:** apply the current project-owned visual contract. Preserve Warm Atelier and Infernal design contracts where assigned; Kungen's monochrome/yellow Psycho-passport language stays local to Kungen. Do not flatten all repos into one palette.
- **Native boundaries:** native kernels, compilers, runtimes and DSP do not depend on browser/CSS presentation layers.
- **Provenance:** source, licence, asset rights, evidence and generated/reference status are recorded for each imported or generated item.

## 6. Dependency-ordered implementation waves

| Wave | Work | Main owners | Exit evidence |
|---|---|---|---|
| 0 — Recover | This register, historical item inventory, unresolved queue, source/branch/PR reconciliation | DAK + all owners | Every recovered item has an owner, state, evidence pointer and next action |
| 1 — Deduplicate | Compare old ideas with current code, tests, schemas, app catalogues and open PRs | DAK integration + relevant owners | No duplicate implementation; conflicts and superseded ideas recorded |
| 2 — Contracts | Versioned JSON/C ABI/Reaper contracts for genuine cross-project edges | Reaper, DAK, Pytyliki, OPlague, VentuSample, Ynifed | Contract tests and compatibility policy |
| 3 — Native foundations | DAK kernel/ABI/ELF/process/service gates; Reaper compiler milestones; Pytyliki C11 utilities | DAK, Reaper, Pytyliki | Reproducible target builds, host tests, QEMU/CI evidence where applicable |
| 4 — Specialist systems | OPlague/Klipot evidence, VentuSample-only audio, Kungen curriculum/design, SAM merge policy, MEMENTO/RIFT and Ynifed data/archive work | Specialist owners | Domain tests, schemas, safety boundaries and release notes |
| 5 — Applications | Mora app catalogue, Illidia/DAKBridge, Kavun, Ka-bon, Gloverty, Unify, wardrobe studio, Potreby integration | DAK + product owners | Functional flows, accessibility, persistence, error/empty/onboarding states |
| 6 — Release | Cross-repo conformance, license/provenance, security review, release packaging and rollback | DAK + all owners | Passing CI, pinned dependencies, verified artifacts, published maturity matrix |

## 7. Recovery queue and limits

The surviving conversation context is a summary, not a complete export of every prior response. Current sibling adoption PRs are [Pytyliki #665](https://github.com/Ivan-VHS/Pytyliki/pull/665), [Reaper #990](https://github.com/Ivan-VHS/Reaper/pull/990), [OPlague #534](https://github.com/Ivan-VHS/OPlague/pull/534), [VentuSample #500](https://github.com/Ivan-VHS/VentuSample/pull/500) and [Kungen #110](https://github.com/Ivan-VHS/Kungen/pull/110). Their contents remain proposals until reviewed and merged. The names Fragile-Baby, Luci, Hellduck and 9circ survive without enough detail to safely reconstruct their functions. Some other projects are represented only by a status label or a screenshot concept. Those items remain explicitly unresolved until the original prompt, generated specification, source excerpt or artifact is available.

This pass does **not** claim to have merged PR #659, imported hidden source files, implemented every feature family or run builds across all repositories. It creates the canonical map needed to perform that work without losing concepts or contradicting current architecture.

## 8. Definition of done

The recovery program is complete only when:
- each historical work item is classified as reused, adapted, superseded with rationale, or explicitly unresolved;
- every retained feature has one repository owner and a canonical source path;
- source and assets have compatible licenses/rights and provenance;
- contracts and dependency directions are versioned and tested;
- implementation maturity is evidence-backed;
- duplicate audio ownership outside VentuSample is absent;
- DAK and Reaper naming is consistent in user-facing product identity;
- current CI and release workflows validate the integrated result.

The machine-readable companion register is `ecosystem/legacy-work-register.v1.json`.

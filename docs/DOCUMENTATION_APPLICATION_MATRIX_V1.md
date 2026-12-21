# Documentation application matrix — Ivan-VHS repositories

**Version:** 1.0  
**Scope:** the ten repositories available to this workspace audit on 2026-12-20. This is an application map, not a claim that every page in every repository has been reviewed.

## Shared rule

[Unified Documentation and Semantics Standard](UNIFIED_DOCUMENTATION_STANDARD.md) is the only cross-repository normative source. Each repository retains its own architecture, domain vocabulary, source-of-truth hierarchy and local Documentation Control. Local standards adapt the shared policy; they do not fork it.

| Repository | Primary domain | Canonical information owners | What must remain distinct during consolidation |
|---|---|---|---|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | C11 processor inspection, diagnostics and bounded measurements | Architecture, feature matrix, C ABI, report schema, benchmark/measurement provenance, tests and workbench guide | Host observations vs simulated hardware; CLI vs desktop; processor facts vs benchmark results; implemented vs proposed subsystems |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Programming language, semantic core, compiler and toolchain | Semantic Core, grammar and language profiles, compiler pipeline, diagnostics, ABI/runtime contracts, conformance corpus and release docs | Syntax acceptance vs semantic support; Python reference path vs native subset; .rpr vs .ka; application effects vs host privileges |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only system, package and device inspection | Architecture, evidence case, input/format contracts, security boundary, feature matrix and operator guide | Inventory vs action; hash/fixity vs authenticity; metadata match vs safety certification; read-only path vs explicitly reversible operation |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Offline audio generation and DSP | Audio architecture, format limits, DSP contracts, deterministic seed/variation rules, plugin lifecycle, presets and user guide | Offline rendering vs real-time playback; resampling vs time-stretch; module identity vs DSP kernel; sample provenance vs rights ownership |
| [DAK](https://github.com/Ivan-VHS/DAK) | Operating-system and native system project | Kernel/boot architecture, source ownership, build contracts, implementation-status matrix, security model, release evidence and recovery procedures | Specified vs boot-tested behavior; host app vs kernel; simulated device path vs physical hardware; platform support vs design intent |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical research corpus and computational evidence | Canonical foundations, notation/glossary, claim registries, proof documents, counterexamples, computational protocols and research index | Definition vs conjecture vs theorem; proof vs finite verification; exact result vs approximation; computational observation vs mathematical proof |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Decision archive, federation language, data language and Nexus integration | Decision/archive contract, YNI grammar and C ABI, .ynq boundary, Reaper-owned Nexus contract, status matrix and docs index | Python archive vs C11 federation layer vs .ynq vs Reaper Nexus; data contracts vs executable semantics; compatibility code vs migration target |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | Local-first task/context records and RIFT contracts | RIFT schemas, workspace/state architecture, lifecycle, persistence/recovery, native API, test fixtures and user guide | Schema vs runtime; injected time vs wall clock; deterministic projection vs notification delivery; reference runtime vs native API |
| [SAM](https://github.com/Ivan-VHS/SAM) | Polyglot safe auto-merge policy and queue planning | Reaper canonical policy, language conformance tests, GitHub/Bash adapter, queue-planning contracts, SQL schema, audit logs and operator guide | One policy vs multiple adapters; eligibility decision vs scheduling; dry-run vs network side effect; auto-merge request vs immediate merge |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Okinawan Neo-Modern Shotokan school and digital curriculum | Core doctrine, THE QUIET FORM, Kihon/Kata/Kumite references, technique library, curriculum, glossary, sources and Jinkaku-roku | Historical karate vs authorial synthesis; traditional kata vs original forms; principles vs techniques; literary inspiration vs copied characters/names; curriculum vs assessment rules |

## Repository-specific adaptation

- Software and system repositories use implementation, tests, schemas, build/release workflows and evidence as the authority for runtime claims.
- Kaskad applies the shared editorial rules without compressing proofs, definitions, negative results, assumptions or epistemic qualifications.
- Kungen applies the shared rules to educational documentation while keeping historical lineage, traditional terminology, original methodology and literary interpretation clearly separated.
- SAM keeps a single canonical merge-gate definition. Language adapters are conformance implementations, not separate policy authorities.
- Multi-surface repositories keep separate contracts for each real execution boundary; similar names do not justify merging distinct APIs, runtimes or data models.


## DAK ANTHEM mobile integration map

The mobile catalogue and adapter registry are maintained in `mobile-dak/contracts/ecosystem-catalog.v1.json` and `mobile-dak/contracts/repository-adapters.v1.json`. These documents are implementation inventories, not a promise that every repository has a native mobile application.

| Repository | Mobile surface | Exact boundary |
|---|---|---|
| DAK | Android companion and installable PWA | Mobile shell preview; not a bootable DAK kernel or custom Android ROM |
| Pytyliki | Native read-only provider | CPU topology and physical/available memory; no mobile benchmark runner, sampled utilization or temperature |
| Reaper | Native signed-int64 evaluator | Pure expression slice; no general `.rpr` runtime or host effects |
| OPlague | Typed read-only evidence publisher | Bounded summary API exists; Android document importer and source authenticity verification remain pending; no driver writes |
| VentuSample | Native offline PCM preview | Deterministic bounded stereo render and waveform metadata; no DAW host, VST/AU or real-time route |
| Kaskad | Native K3 integer slice | Canonical signed-int64 evaluation; no arbitrary precision or proof assistant |
| MEMENTO | Native RIFT/Capsule Pocket | Local task/memo/alert persistence and lifecycle; no sync, push delivery or advanced thread views |
| Ynifed | Canonical repository reference | No native mobile Workbench or duplicated decision database |
| SAM | Read-only policy reference | No authenticated check aggregation, merge queue mutation or PR merge action |
| Kungen | Published handbook link | Browser-readable canonical handbook; no offline mirror or progress sync |

The Android companion and PWA are separate surfaces: the MEMENTO Pocket native store is not exposed by the PWA. Every adapter must preserve the peer repository as the owner of its domain data and semantics. Unsupported capabilities remain unavailable rather than being emulated with synthetic values.

## Required navigation and maintenance

1. The root README links to the local documentation index and local documentation-control page.
2. The local index links to this repository-wide standard and the repository's canonical topic owners.
3. Each local Documentation Control page names the facts that may not be compressed away for that domain.
4. New pages are linked from the topic hub and root/index in the same change.
5. Superseded pages remain clearly marked and linked until references are migrated; no blind file deletion.
6. A documentation cleanup reports the actual scope reviewed and checks performed. A sample is labelled a sample.

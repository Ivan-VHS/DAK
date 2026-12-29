# Potreby — ecosystem capability calibration v1

## Scope and evidence

This calibration covers all eight peer repositories visible to the connected GitHub account during the update. Potreby is the target and is not counted as a peer.

| Peer | Main application in source audit | Selected product modules |
|---|---|---:|
| Pytyliki | Pytyliki Workbench | 13 |
| Reaper | Reaper Studio | 14 |
| OPlague | OPlague Desktop Workbench | 12 |
| VentuSample | VentuSample Studio | 13 |
| DAK | Mora Native Desktop | 14 |
| Kaskad | Kaskad Workbench | 12 |
| SAM | Gatehouse Merge Control Center | 13 |
| Kungen | KUNGEN Digital Handbook | 13 |
| **Total** | **8 repositories** | **104 modules** |

The source-authoritative machine-readable audit manifests and quality profiles are linked repository-by-repository in `ecosystem/README.md`; this integration records their inventory, module counts, engineering implications and source provenance without flattening foreign source code into the game. The product audits were read from `feat/product-core-audit-v1` review branches and have not been treated as merged source. Their status labels are inventory observations, not proof of live or release-ready functionality. Each peer's `MODULE_WEIGHT_PROFILE.v1.json` was read from `main`. Quality-profile module records total 70.

## Calibrated reuse

| Peer | Capabilities / details considered | Potreby application and boundary |
|---|---|---|
| Reaper | Lexer/parser, semantic analysis, FlowIR, verifier/lowering, runtime, standard library, CLI, LSP/DAP, packages, quality/refactoring and Studio | Keep .rpr as a pinned reference/prototype path. It does not prove that the native C++ host runs Reaper code. |
| DAK | Mora shell, window manager, compositor, boot, kernel, memory, processes, DABI64, VFS, IPC/services, package manager, capabilities/security, drivers and compatibility/game bridge | Keep Potreby a user-space game. OS, desktop, package and privilege ownership stays in DAK. |
| Pytyliki | Host/CPU profile, bounded observations, measurement engine, CPU/memory probes, benchmark suite, affinity lease, embedded workbench, linker maps, receipts, compare and qualification | Use source provenance and bounded/reproducible build evidence. No host tuning or privileged probing is added to the game. |
| OPlague | Device graph, bounded package parser, UDRV contract, compatibility matching, signature/provenance, driver plan, privilege broker, recovery receipts and providers | Reuse fail-closed path/archive validation patterns only. Potreby does not install drivers or mutate devices. |
| VentuSample | Creative sessions, sample ingestion/chopping, musical time/groove, sampler/tone lab, DSP, plugin lifecycle, stochastic routing, meters and deterministic render receipts | Respect production ownership: VentuSample owns audio creation and DSP. Potreby only consumes explicitly assigned, finished MP3 themes through its game music player; this is not an audio-production capability. |
| Kaskad | Exact K3 arithmetic, calculator, definition book, claim ledger, proof desk, finite experiments, counterexamples, receipts and publication | Use integer/boundary tests and bounded deterministic calculations. Finite tests are not universal proofs of gameplay balance. |
| SAM | PR intake, evidence snapshots, merge policy, queue planner, change graph, test impact, reviews, provider adapter, auto-merge actuator, immutable receipts and observability | Fail-closed evidence and mandatory build gates. Predicted test impact never skips required checks. |
| Kungen | Handbook, curriculum, technique atlas, Kihon, kata/bunkai, renkei, learning paths, practice logs, safety, competency and editorial provenance | Use stable IDs and traceable content sources for game records. Its unrelated martial-arts curriculum is not imported into gameplay. |

## Scoring and calibration

The common quality dimensions are functional depth 25%, contract integrity 20%, tests/conformance 20%, reliability/safety 15%, operations/observability 10%, and documentation/examples 10%. These numbers define a review rubric; they are not a measured Potreby score.

Module priority weights (1–5) are separate from maturity. Maturity advances only with evidence through specified → implemented → tested → integrated → release_verified. No synthetic completion percentage is reported.

## Product boundary

The default target stays the native C++20/X11 game under 02-Current-Source/v0.4.0. Reaper remains a separately qualified reference path; DAK integration material remains a contract; candidate art is not automatically shipped. Audio production and DSP remain outside Potreby; six selected finished MP3s are consumed only as in-game themes. Online PvP and rollback are not claimed. Cross-repository reuse means adopting verified contracts and engineering discipline, not flattening peer code into one binary.

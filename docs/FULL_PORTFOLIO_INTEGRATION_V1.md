# Full Ivan-VHS portfolio integration into Duck

**Status:** source federation contract and integration map, 2026-12-26. This document does not claim every upstream feature already runs inside the Duck kernel or Mora session.

## Included repositories

The import covers all eight external repositories. Kungen is explicitly excluded.

| Source | Domain and functionality | Duck integration boundary | Source checkout |
|---|---|---|---|
| Pytyliki | Native C11 host inspection, CPU/memory topology, bounded benchmarks, software-GPU fallback, Embedded C Workbench | Read-only host evidence and qualified native mechanisms; not a kernel driver | ecosystem/Pytyliki |
| Reaper | Programming language, compiler/toolchain, runtime, diagnostics, CLI, Studio, LSP/DAP, ImageForge | User-space language/workbench and bounded subprocess/ABI contracts | ecosystem/Reaper |
| OPlague | Windows device/driver inventory, PE/package/signature evidence, hashes, SBOM, GPU telemetry | Read-only evidence by default; explicit confirmation for supported host operations | ecosystem/OPlague |
| VentuSample | Procedural sample generation, multitrack audio, routing, synthesis/effects, offline DSP and export | Sole audio/DSP owner; offline user-space integration by default | ecosystem/VentuSample |
| Kaskad | Mathematical research corpus, assumptions, claims, proofs, counterexamples and K3 notation | Research artifacts and bounded host tools; computation is not proof | ecosystem/Kaskad |
| SAM | Safe GitHub auto-merge policy, review/status eligibility, queue planning, auditable reconciliation | External GitHub delivery control plane; not a kernel or OS runtime service | .cache/duck-portfolio-sources/sam |
| Potreby | Native fighting game, fighter roster, combat/replay data, sprite and animation pipeline | Unprivileged game process; existing DAK combat adapter and Illidia manifest are retained | .cache/duck-portfolio-sources/potreby |
| DIND | Reaper-native film/anime production plans, storyboards, character bibles, keyframes/motion, QC, VFX, sound and delivery orchestration | User-space creative control plane; provider inference/rendering requires an approved host adapter | .cache/duck-portfolio-sources/dind |

## Why two checkout mechanisms are used

Five peers use SHA-1 Git commit identifiers and are represented by real superproject gitlinks, under one canonical ecosystem/ directory. Duplicate federation/ gitlinks are removed; source ownership and history remain in each upstream repository.

SAM, Potreby and DIND use SHA-256 Git object identifiers. The Duck superproject uses SHA-1 gitlinks; encoding their 64-character commit IDs as ordinary submodule entries would create invalid references. They therefore use full independent Git clones under .cache/duck-portfolio-sources/, which is ignored by DAK Git. The source object format is preserved, not converted or flattened.

The full-source manifest is federation/full-portfolio-import.v1.json. federation/repositories.v1.json remains the focused SHA-1 submodule registry. Exact pins are reproducible snapshots; the sync utility fetches all published branch and tag refs into local remote-tracking refs without merging or advancing the pinned checkout.

## Import and verification

From a full Duck checkout with Git installed:

~~~sh
python tools/sync_portfolio_sources.py validate --json
python tools/sync_portfolio_sources.py sync --json
python tools/sync_portfolio_sources.py status --json
~~~

The sync command initializes the five SHA-1 submodules, then fetches all branches and tags for each source. It clones the three SHA-256 sources with full history, verifies object format and pinned commit, and fetches all branches and tags. When Git LFS is installed it also fetches all LFS objects; use --skip-lfs only when that download is intentionally not wanted. The utility refuses to overwrite dirty source checkouts or a path whose origin URL differs from the manifest.

Status reports actual commit, object format, shallow-clone state and count of remote/tag refs for each source. A missing or mismatched checkout remains explicitly incomplete.

## Integration is not blind code execution

The entire repository history and branch/tag references are imported as source material. That does not mean every divergent branch is merged into Duck main, every feature is ABI-compatible, or all workbench functions become kernel syscalls. Branches may contain mutually exclusive experiments, stale revisions, generated data, host-only programs, hardware-specific behavior or incomplete prototypes. Each branch-level feature must be reconciled against canonical project contracts and tested before runtime adoption.

The import utility never builds, loads, launches or executes peer source. It does not install drivers, change firmware, configure audio devices, or request GitHub merges. Native integration remains owner-preserving:
- Duck owns boot, kernel, DABI64, platform capability enforcement, system services and Mora.
- Reaper owns language/compiler semantics and general developer tooling.
- Pytyliki owns bounded native host mechanisms and measurements.
- OPlague owns device/driver evidence and its guarded Windows user-mode workflows.
- VentuSample owns audio and DSP.
- Kaskad owns mathematical definitions and proof status.
- SAM owns safe GitHub merge mediation.
- Potreby owns game-domain behavior and assets.
- DIND owns creative production orchestration and work orders; real rendering needs configured providers and explicit approval.

## License and provenance

The root LICENSE file was verified for the five SHA-1 peers and for SAM and Potreby (MIT for Pytyliki; Apache-2.0 for Reaper, OPlague, VentuSample, Kaskad, SAM and Potreby). No root LICENSE file was found for DIND in the inspected revision; its status remains review-required. Do not copy or redistribute DIND source/assets into the Duck tree until authoritative licensing and third-party asset provenance are reviewed.

An initialized source checkout is not proof of native integration, bootability, trust, release inclusion or complete feature parity. Those require subsystem-specific adapters, executable contract tests, target-specific CI evidence and release qualification.

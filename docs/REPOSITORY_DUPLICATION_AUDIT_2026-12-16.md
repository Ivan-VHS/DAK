# Repository Duplication Audit — 2026-12-16

**Scope:** 11 accessible repositories under `Ivan-VHS`.  
**Decision:** consolidate proven shared application-shell code; keep independent products and their repositories separate.

## Executive result

The only confirmed application-level duplicate suitable for immediate replacement was the shared Control Center shell. Ten repositories carried the same renderer, page shell, styles and catalog validator:

`DAK`, `Pytyliki`, `Reaper`, `OPlague`, `VentuSample`, `Kaskad`, `Ynifed`, `MEMENTO`, `SAM`, and `Kungen`.

The synchronized v1.1.0 shell replaces only:

- `control-center/app.js`
- `control-center/validate.py`

The per-repository `control-center/catalog.json`, main application entry point, CSS, HTML and product sources remain local. The tenth? No: the eleventh repository, `Ponble`, has no Control Center directory in the inspected default-branch tree.

## Confirmed duplicate implementation clusters

These are exact source duplicates, not assumptions based on similar filenames:

| Cluster | Repositories | Verified repeated files | Decision |
|---|---|---|---|
| Control Center shell | 10 repositories listed above | `app.js`, `index.html`, `styles.css`, `validate.py` | **Synchronized in the v1.1.0 PR set.** |
| CLife | Pytyliki, Reaper, OPlague, VentuSample | `tools/clife.py`, `.clife/engine.py` | Keep the current copies until callers, configuration and failure semantics are mapped; then publish a versioned contract. |
| Beelzebul / Veelsevul | Pytyliki, Reaper, OPlague, VentuSample | `federation.py` and `guard.py` repeat across all four; `scanner.py`, audit scripts and native AppGuard sources repeat across subsets | Treat as shared policy/inspection infrastructure, not as four separate applications. Consolidate only after verifying policy ownership and per-repository configuration boundaries. |
| CareGuard | Reaper, OPlague | `reaper/careguard.py`, `oplague/careguard.py` | Reaper is the likely policy owner; verify import sites and OPlague's read-only contract before replacing either copy. |
| Mobile backend runtime | Reaper, Kaskad | `mobile/backend/runtime_v1.py` | Do not remove Kaskad's copy until its callers and dependency boundary are proven; Kaskad remains a separate research product. |
| Realization gate | Ynifed, MEMENTO | `tools/realization_gate.c` | Candidate for a shared evidence contract; keep each repository's evidence inventory independent. |

A matching file hash does not by itself prove that two applications have interchangeable runtime behavior. The clusters above are therefore recorded as source-level duplicates and staged migration candidates, not wholesale deletion instructions.

## DAK embedded project snapshots

The directories under `DAK/projects/*` are partial integration snapshots, not full mirrors. A whole-directory replacement from an upstream repository would destroy DAK-specific integration material and is explicitly out of scope.

| Upstream product | Snapshot files | Upstream files | Same blob | Same path, different blob | Snapshot-only | Upstream-only |
|---|---:|---:|---:|---:|---:|---:|
| Pytyliki | 327 | 1,210 | 197 | 121 | 9 | 892 |
| Reaper | 426 | 2,552 | 178 | 234 | 14 | 2,140 |
| OPlague | 286 | 725 | 150 | 126 | 10 | 449 |
| VentuSample | 282 | 700 | 157 | 114 | 11 | 429 |

The inspected Kaskad, Ynifed, SAM and Kungen project snapshots contain only a README-level entry, not a full source mirror. Snapshot synchronization must therefore be selected by explicit path and contract, never by directory replacement.

## Ownership constraints

- DAK owns the operating-system, kernel, platform and cross-project integration boundary.
- Reaper owns its language/toolchain and general application-policy orchestration.
- Pytyliki owns hardware characterization and bounded native mechanisms.
- OPlague remains read-only device/driver inspection.
- VentuSample is the sole owner of audio and DSP implementations.
- Kaskad, Ynifed, MEMENTO, SAM and Kungen remain independent products with their own product contracts and evidence.

## Audio migration discrepancy

Pytyliki's migration documentation says portable DSP ownership moved to VentuSample, and VentuSample contains a compatibility implementation. However, Pytyliki's CMake configuration still builds and installs `pytyliki_audio_dsp` and retains audio/genre analysis tests and an example. This conflicts with the single-owner boundary.

**Do not delete those files blindly.** The next migration must inventory every include, target, test and example; compare the C ABI and numerical behavior against VentuSample; move any still-needed analysis contract/tests to VentuSample; then remove the Pytyliki targets and sources in a separate reviewed PR. Until that parity check is complete, the discrepancy is recorded as unresolved rather than silently masking it.

## Completed in the v1.1.0 synchronization

- One hardened Control Center renderer and validator were distributed to ten repositories.
- Catalog link validation is constrained to HTTPS links inside the owning GitHub repository.
- Catalog source paths must be safe repository-relative paths and resolve inside the checkout.
- HTML is rendered with DOM text nodes; external links use `noopener noreferrer`.
- The DAK reference standard and federation manifest record the common shell version.
- Each repository has its own reviewable pull request. No default branch has been modified by this synchronization.

## Required next migration discipline

For each remaining duplicate cluster, record canonical owner, call sites, public API/ABI, configuration differences, tests and rollback path. Replace files only when those checks prove equivalence. Preserve the independent repositories and all repository-specific catalogs, evidence and product entry points.

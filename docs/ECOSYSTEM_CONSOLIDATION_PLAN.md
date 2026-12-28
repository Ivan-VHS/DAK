# Ecosystem consolidation plan

**Snapshot:** 2026-12-28  
**GitHub owner:** `Ivan-VHS`  
**System product:** Duck  
**Integration host:** `Ivan-VHS/DAK`  
**Machine-readable contract:** [`federation/ecosystem-map.v1.json`](../federation/ecosystem-map.v1.json)

## Decision

Do not collapse the current repositories into one physical monorepo. The useful consolidation is a set of product constellations with explicit versioned interfaces, while each product keeps its own source of truth, tests, release lifecycle and issue history.

The existing Duck federation already materializes eight upstream repositories as ordinary tracked files under `source-portfolio/`, with pinned source commits, licenses, object formats and inventories. It is not a submodule collection. That is the right integration mechanism for a broad source workspace, provided the mirror is not confused with runtime integration.

## Proposed product constellations

| Product constellation | Repositories | Consolidation decision |
|---|---|---|
| Duck platform and host evidence | `DAK`, `Pytyliki`, `OPlague` | One platform family; keep all three repositories. Duck owns OS/platform contracts, Pytyliki owns bounded C11 host/processor evidence, OPlague owns Windows device/driver inspection. |
| Developer toolchain and delivery | `Reaper`, `Builder-UPT`, `SAM` | One developer workflow suite; keep separate products. Reaper owns language semantics, Builder-UPT owns local build orchestration, SAM owns merge eligibility/queue decisions and requests host auto-merge. |
| Creative and media production | `DIND`, `VentuSample` | One composable production pipeline; keep separate. DIND produces deterministic production work orders; VentuSample owns audio/DSP and rendering. |
| Duck application ecosystem | `Potreby` | Keep as an independent unprivileged application integrated through an application manifest and launch contract. |
| Mathematical research | `Kaskad` | Keep independent; expose exact-computation capabilities only through stable APIs when a real consumer exists. |
| Knowledge and training | `Kungen` | Keep independent as a handbook and learning product. It is intentionally outside the current eight-repository Duck source portfolio. |
| Unclassified / hold | `Noi` | No consolidation or file changes until its purpose and intended lifecycle are explicitly established. |

## What is already consolidated

The current source-federation registry is `federation/repositories.v4.json`. It pins these eight upstream repositories beneath `source-portfolio/`:

- `Pytyliki`
- `Reaper`
- `OPlague`
- `VentuSample`
- `Kaskad`
- `SAM`
- `Potreby`
- `DIND`

The federation documentation explicitly excludes `Kungen`. `Builder-UPT` and `Noi` are also separate from this source portfolio. Do not add them merely to make the list look uniform.

The file-level federation is useful for discovery, cross-project inspection and pinned source availability. It does **not** mean the imported source has been built, launched, ported to the native Duck ABI, or integrated into Mora or the kernel.

## Recommended integration work

### 1. Duck platform and host evidence

Keep the boundary between privileged Duck mechanisms and user-space inspection tools. The next useful shared contract is a versioned, read-only host-evidence record that can represent processor topology, memory/ISA observations, device identity, driver package metadata, evidence provenance and freshness. OPlague's confirmed system-change operations must remain a separate capability path; a read-only report must never silently authorize a mutation.

### 2. Developer toolchain and delivery

Use one end-to-end workflow without merging the three authorities:

1. Reaper parses, validates and owns the meaning of Reaper programs.
2. Builder-UPT detects the project, plans a dependency-aware build and runs only explicitly approved toolchain commands.
3. SAM evaluates captured PR evidence, plans queue progression and asks GitHub to enable auto-merge only when policy permits.
4. GitHub remains the final merge authority; required checks and branch protection stay enabled.

The common layer should be versioned build/receipt and delivery-event contracts, not duplicated compilers or a second merge actuator.

### 3. DIND and VentuSample

Define an audio work-order contract with explicit sample rate, channel layout, tempo, source references, deterministic seed, requested processing graph, output format, artifact hashes and QC receipt. DIND may request and consume audio deliverables; VentuSample remains the implementation owner for DSP, mixing and rendering. A planned work order must not be reported as a rendered film or finished soundtrack.

### 4. Potreby and Duck

Keep gameplay and asset pipelines in Potreby. Duck should own application discovery, permissions, process/window lifecycle and packaging contracts. Integration should be through a manifest and user-space launch path, never by moving gameplay code into the OS core.

### 5. Kaskad and Kungen

Keep their research and editorial authorities separate. Reusable mathematical computation or publishing adapters may be consumed by other projects, but research evidence, proof status, training methodology and source provenance remain owned by their respective repositories.

## Physical merge criteria

No physical repository merge is recommended in this snapshot. Reconsider a merge only when all of the following are true:

- Both repositories are parts of the same user-facing product, not merely adjacent tools.
- They share release/versioning and support obligations.
- Their build/test graphs and contribution ownership can be unified without hiding platform, privilege, license or runtime boundaries.
- A migration preserves history, licenses, provenance, CI protections and reproducible releases.
- The new layout demonstrably reduces maintenance instead of just moving folders.

A shared brand, a common language, a `reaper-ops/` folder or a source mirror is not by itself a sufficient reason to merge histories.

## Delivery sequence

| Priority | Work | Completion evidence |
|---|---|---|
| P0 | Keep the current eight-source federation pinned and verifiable. | Registry validation, source inventory and federation tests pass. |
| P1 | Publish this ecosystem map and validate it against the federation registry. | `python tools/validate_ecosystem_map.py` exits successfully. |
| P2 | Standardize the Duck host-evidence and app-manifest interfaces. | Versioned schemas, examples and consumer tests exist. |
| P3 | Standardize Reaper/Builder-UPT build receipts and SAM delivery events. | Shared conformance fixtures pass; no duplicate policy or build authority. |
| P4 | Specify DIND-to-VentuSample audio work orders. | Validated job/result examples and artifact/QC receipts exist. |
| P5 | Evaluate any physical consolidation from measured duplication and lifecycle cost. | Written ADR with migration, rollback and release plan. |

## Non-goals

- Do not delete, archive, rename or transfer any repository as part of this plan.
- Do not merge histories or replace independent upstream repositories with a single source of truth.
- Do not enable automatic building or execution of federated source trees.
- Do not claim source availability equals native runtime integration.
- Do not modify `Noi` as part of this change.

## Validation

Run from the Duck repository root:

```sh
python tools/validate_ecosystem_map.py
python -m unittest tests.test_ecosystem_map -v
python -m unittest tests.test_repository_federation -v
```

The validator checks that every declared federated project and source path agrees with `federation/repositories.v4.json`, and that repository/group references are internally consistent.

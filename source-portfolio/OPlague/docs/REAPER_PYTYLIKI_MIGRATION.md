# Reaper + Pytyliki migration inventory

**Migration workstream:** `RPR-PYT-MIGRATION-2026` · **Slice:** `MIG-05`  
**Status:** inventory and target ownership proposal; source migration is not complete.

## Target architecture

Reaper owns OPlague's application and domain behavior: package-inspection orchestration, normalized evidence semantics, candidate-graph policy, report composition, workbench workflows, user-facing decisions and versioned integration contracts.

Pytyliki owns the native implementation boundary: bounded binary/archive parsing primitives, hashing and byte processing, Windows read-only PnP collection, hardware/telemetry access and native resource-safe compute. The contract between them is versioned, fixed-width and explicit.

No third executable product-language stack is retained. Existing implementations are migration inputs only until Reaper/Pytyliki parity and CI evidence exist.

## Baseline source inventory

The 2026-11-29 recursive `main` tree contains 364 entries: 117 `.py`, 2 `.rs`, 2 `.rpr`, 35 `.yml`, plus JSON/Markdown/schema assets. It also contains Python application modules such as `oplague/`, `tools/`, and root-level `oplague_app.py`, `oplague_app.py`/`oplage_app.py`, `budget_planner.py`, `ui_motion.py`, and `ui_theme.py`.

Rust exists as a bounded Pytyliki diagnostics ABI consumer under `crates/pytyliki-diagnostics-abi/`; it is not the main workbench. Reaper source fixtures are currently a small fraction of the tree.

## Ownership and migration table

| Current area | Target owner | Migration requirements |
|---|---|---|
| INF/ZIP/UDRV inspection and bounded parsing | Pytyliki native parser + Reaper policy | Preserve entry/path/size/compression limits, path traversal defenses, deterministic diagnostics and exact error IDs |
| Windows PnP inventory | Pytyliki | Read-only native query, unknown/unavailable states, field provenance and no device mutation |
| Device graph and exact normalized hardware-ID matching | Reaper | Candidate-only edge semantics; do not rank, certify or install drivers |
| Metrics and profile comparisons | Reaper + Pytyliki | Reaper declares dimensions/meaning; Pytyliki performs bounded kernels with reference vectors |
| SHA-256, canonical digest and file identity | Pytyliki | Bounded native bytes API; integrity metadata is not a digital signature |
| Reports, schemas and federation | Reaper | Versioned JSON contracts, explicit provenance, deterministic composition and compatibility tests |
| Workbench application logic/UI | Reaper | Reaper-owned UI/session contract; Pytyliki provides native platform primitives |
| Rust diagnostics-ABI consumer | Pytyliki | Port behavior into the canonical Pytyliki native interface; remove Rust after ABI parity |
| Python tests, scripts and helpers | Reaper or Pytyliki | Port each executable test/validator and retain fixtures/reference data |

## Safety and compatibility rules

- Maintain the read-only product boundary. No driver installation, removal, enable/disable, loading, firmware writes or package payload execution.
- Treat INF, ZIP, UDRV and imported reports as untrusted. Enforce limits before parsing/decompression, and never extract arbitrary payloads to a target filesystem.
- Exact hardware-ID matches produce candidate evidence only. No compatibility certification or trust verdict may be inferred from a match.
- Device fingerprints remain pseudonymous/linkable where currently specified; document this accurately rather than claiming anonymization.
- GPU telemetry stays source-attributed and read-only. Missing values remain unknown; SHA-256 is not publisher authentication.
- Native ABI calls require an explicitly configured trusted library, checked version/size and caller-owned buffers.

## Acceptance gates

1. All Python/Rust executable components are mapped to an owning Reaper or Pytyliki module and stable source IDs.
2. Each package parser has malformed, oversized, adversarial path, archive-bomb and unsupported-version test fixtures.
3. PnP and telemetry paths have read-only tests, provenance checks and unknown-value coverage.
4. Device graph and report output retain deterministic golden vectors and schema compatibility tests.
5. The Rust adapter is replaced only after native ABI behavior and error mapping match.
6. The UI and every CLI/report workflow run without Python/Rust/Node/JavaScript application runtimes.
7. Documentation, project contract and release metadata record actual migration status; removed code is backed by parity evidence.

**Completion statement:** this is the MIG-05 inventory and target contract. It does not claim OPlague has been ported.
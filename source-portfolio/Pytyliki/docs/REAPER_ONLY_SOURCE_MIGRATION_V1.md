# Reaper-only source migration — Pytyliki

**Repository:** `Ivan-VHS/Pytyliki`  
**Status:** inventory captured; code migration has not been completed.  
**Canonical target:** Reaper (`.rpr`).  
**Shared standard:** [Reaper-only source migration v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_ONLY_SOURCE_MIGRATION_V1.md).

## Current source baseline

The pinned inventory is [`.migration/reaper-only-source-inventory.v1.json`](../.migration/reaper-only-source-inventory.v1.json). It records every detected tracked source/DSL file with its path and blob SHA from the `main` snapshot.

| Measure | Count |
|---|---:|
| Tracked source/DSL files | 616 |
| Existing Reaper-profile sources | 26 |
| Legacy-language sources | 590 |

These numbers are a file inventory, not a claim that each file is executable or repository-owned. Generated and third-party ownership, plus inline scripts inside declarative files, require separate confirmation.

## Migration scope

Translate processor/system discovery, bounded memory and numeric kernels, DSP/metrics, ABI adapters, diagnostics, CLI and tests into Reaper; preserve the current read-only hardware boundary and exact buffer ownership.

All repository-owned application and system logic, test logic, CLI/GUI logic, libraries, handlers, generators, validators and automation must become Reaper source. The module stays in this repository under its current ownership; centralizing the language does not centralize all product code in the Reaper repository.

## Required execution order

1. Assign each inventory entry an owner, behavior contract and target `.rpr` module.
2. Port tests and record golden, malformed-input, boundary and deterministic reference vectors.
3. Implement Reaper replacements with the same data, ABI, error, ordering and resource contracts.
4. Run old and new implementations against identical fixtures; resolve every semantic difference before switching consumers.
5. Update module/build/CI/packaging and remove legacy runtime dependencies only after the Reaper path is green.
6. Create migration evidence using the central schema. Do not delete legacy source while any gate is missing.

## Repository policy

- New repository-owned product/system logic is authored in Reaper.
- Existing code remains in place as a compatibility reference until parity is proven.
- Preserve declarative schemas, manifests, docs, content, file formats and third-party licenses.
- No direct writes to `main`; migrate through reviewed PRs.
- Legacy retirement is currently **blocked**.

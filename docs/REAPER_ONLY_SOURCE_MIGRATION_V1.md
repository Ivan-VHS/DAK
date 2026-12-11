# Reaper-only source migration — DAK

**Repository:** `Ivan-VHS/DAK`  
**Status:** inventory captured; code migration has not been completed.  
**Canonical target:** Reaper (`.rpr`).  
**Shared standard:** [Reaper-only source migration v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_ONLY_SOURCE_MIGRATION_V1.md).

## Current source baseline

The pinned inventory is [`.migration/reaper-only-source-inventory.v1.json`](../.migration/reaper-only-source-inventory.v1.json). It records every detected tracked source/DSL file with its path and blob SHA from the `main` snapshot.

| Measure | Count |
|---|---:|
| Tracked source/DSL files | 1322 |
| Existing Reaper-profile sources | 234 |
| Legacy-language sources | 1088 |

These numbers are a file inventory, not a claim that each file is executable or repository-owned. Generated and third-party ownership, plus inline scripts inside declarative files, require separate confirmation.

## Migration scope

Translate boot and kernel logic, architecture paths, system services, desktop/Mora behavior, applications, CLI, build helpers and tests into Reaper; preserve boot layouts, DABI64, interrupt/syscall contracts and privilege boundaries.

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

# OPlague — Verse-derived device and package product portfolio v1

The portfolio is stored in `data/verse-product-registry.v1.json` and accessed through `oplague/verse_products.py`.

## Scope

The registry contains 44 independently identified product directions (L01–L44) for device inventory, driver and DLL inspection, package analysis, dependency graphs, provenance, compatibility evidence and offline diagnostics.

The Python reader validates the registry schema version, exact entry count, stable IDs, unique source lines, product kinds and maturity state. It performs no device or package mutations.

## Native stack

Use the existing Python 3.10+ OPlague application and test conventions. Do not introduce Electron/WebView2, a new runtime, or an arbitrary code-execution path.

## Safety boundary

All product directions inherit OPlague's inspection-only posture:
- no driver installation, removal, loading or modification;
- no DLL loading or payload execution;
- no device reconfiguration;
- imported files remain untrusted and resource-bounded;
- signatures, hashes and hardware-ID matches are evidence, not automatic safety or compatibility verdicts.

## Repeated chorus

L21–L24 remain unique product identities. The repeated chorus is a second review and refinement pass over candidate selection, device-class federation, resource-conflict analysis and evidence governance.

## Completion requirements

Every product requires a bounded parser or data path where relevant, provenance-bearing reports, explicit unknown states, tests for hostile inputs and a documented distinction between observation, heuristic and verified fact.

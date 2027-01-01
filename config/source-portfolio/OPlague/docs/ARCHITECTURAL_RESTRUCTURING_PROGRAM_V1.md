# OPlague Architectural Restructuring Program v1

**Status:** first package extraction staged in PR; full application decomposition remains staged (CI pending).  
**Review basis:** repository tree and read-only device/package contracts inspected on 2026-12-02

## Mission

Separate OPlague's user workflows, inspection domain, platform adapters, reporting and presentation so that each can be tested without loading a desktop application or touching a real device.

## Non-negotiable invariants

- OPlague remains a Windows-first, read-only hardware and driver-package inspection workbench.
- Imported INF, ZIP, UDRV and other package content is untrusted input; inspection never executes or installs payloads.
- Exact-ID graph edges are candidate evidence, not compatibility certification.
- Device and GPU snapshots remain bounded, versioned and explicit about unknown fields and provenance.
- Pytyliki native FFI remains opt-in and requires a caller-selected trusted library with ABI validation.
- No Electron/WebView2 application runtime or hidden device-modification workflow is introduced.

## Observed structural baseline

The repository has an `oplague/` package for local-first behavior, plugins, transactions and impact; a broad `tools/` collection for inspection, device graphs, metrics, reports, telemetry and federation; `crates/pytyliki-diagnostics-abi/`; tests; and multiple root-level application/UI entry files. Both `oplage_app.py` and `oplague_app.py` exist. Their actual entry-point, packaging and import relationships must be traced before selecting a canonical launcher or consolidating them.

## First source-level decomposition — staged in PR

Two responsibilities have been extracted from the root desktop module into the existing `oplague/` package:

- `oplague/package_inspector.py` now owns bounded INF/ZIP metadata inspection, INF decoding, archive path/type checks, size/entry/compression limits and package hashing.
- `oplague/device_inventory.py` now owns the fixed, read-only Windows PnP query and conversion of inspection reports into candidate driver records.

`oplage_app.py` remains the desktop composition root and imports these functions from the package. The existing `oplague_app.py` compatibility launcher and public import names remain in place. Existing inspector tests continue to exercise the established import surface.

The GUI class is still a large module and the full platform/application/reporting graph remains to be extracted. No launcher is removed, no package is executed, and no driver/device mutation is introduced. CI is pending for this branch.

## Target component boundaries

| Component | Owns | Does not own |
|---|---|---|
| Domain records | device identity, package metadata, evidence, candidate edges, normalized measurements | OS calls or UI widgets |
| Inspection use cases | bounded INF/ZIP/UDRV/PE/signature inspection | payload execution or installation |
| Platform adapters | Windows PnP/PowerShell, NVIDIA telemetry and OS-specific acquisition | policy verdicts and domain mutation |
| Analysis | exact-ID candidate graph, profile metrics, deltas and impact | live device collection |
| Reporting | deterministic envelopes, exports, manifests and hashes | sensor acquisition |
| Application layer | user-selected workflows and transaction coordination | inspection implementation details |
| Presentation | native desktop views, theme and motion | hardware access and package parsing |
| Federation | Reaper reports and opt-in Pytyliki ABI consumer | implicit cross-process or shared-state coupling |

Dependency direction: presentation -> application workflows -> domain/use cases; platform adapters provide observations to application workflows; reporting serializes validated domain results. Analysis remains pure over supplied records.

## Reconstruction sequence

1. Trace both root app launchers, packaging metadata, imports and UI startup; record the canonical runtime path before consolidating anything.
2. Inventory `tools/` by responsibility, imports, side effects, direct OS calls and test ownership.
3. Extract immutable domain records and boundary validators from UI and platform code.
4. Keep OS acquisition behind narrow adapters and pass bounded snapshots into pure inspection/analysis functions.
5. Isolate report composition/export and federation behind versioned schemas.
6. Split workflows so a package inspection or report test does not import the full desktop shell.
7. Remove duplicate helpers or entry points only after import-graph and packaging tests prove compatibility.
8. Update contracts, architecture maps and user-facing documentation from actual code ownership.

## Priority seams

- Root launcher duplication and GUI startup side effects.
- INF/ZIP/UDRV/PE parsing versus filesystem/platform access.
- Device inventory versus normalized snapshot records.
- Exact-ID graph analysis versus device collection.
- Report composition versus telemetry and federation.
- Pytyliki ABI adapter versus the rest of the Python application.

## Acceptance gates

- Core inspection and report tests run without Windows hardware or a GUI session.
- Untrusted archives and manifests remain bounded against traversal, duplicate keys, oversized entries and decompression abuse.
- No test or production flow installs, extracts-and-executes, enables or modifies a driver/device.
- Platform adapter failures preserve explicit unknown/error states.
- Snapshots and reports validate against versioned schemas and remain deterministic.
- Launcher consolidation preserves supported commands, packaging and user data.

## Explicitly out of scope

No driver installation, compatibility certification, automatic repair, broad rewrite of every tool, or removal of either launcher before its consumers are understood.

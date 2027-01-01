# OPlague Workbench — Folder Command Deck

**Purpose:** read-only device inventory, selected driver-package inspection, hardware-ID matching, signature metadata review and source-attributed local evidence.

**Maturity:** Python Workbench is the primary packaged Windows application; Rust/Slint desktop is a separate native workspace surface with incomplete parity to every Python inspection path.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Choose an inspection source and bounded workflow | PnP inventory, INF/ZIP/UDRV package, hardware IDs, signature metadata, OPL plans, saved evidence cases |
| **Center — Context Workbench** | Inspect a selected device, package or report | Input identity, parser result, candidate matches, warnings, file/resource bounds and report preview |
| **Right — Live State, Schema & Execution Log** | Preserve provenance and uncertainty | Source path, collector, capture time, digest, signature metadata, candidate relations, parser limits and JSON evidence |

## Capability Index

- **Windows Plug-and-Play inventory:** observe device identity, status and manufacturer metadata on Windows.
- **Package inspection:** parse bounded INF, ZIP and UDRV inputs; validate paths, entry counts, sizes, hashes and metadata.
- **Hardware-ID matching:** normalize exact identifiers and produce candidate relations for manual review.
- **Authenticode metadata:** inspect signer, signature and timestamp metadata; a valid signature does not certify a driver as safe.
- **OPL plans:** check/run typed, bounded, workspace-confined inspection plans for supported inputs.
- **Evidence Case:** preserve ordered local JSON inspection records and append-only hash linkage; it is not a digital signature.

## Context Workbench

Always identify the selected source and whether it is live PnP metadata, an untrusted package file or a saved report. Surface parser warnings, unsupported fields, skipped items and resource-limit outcomes before presenting a candidate match.

## Live State, Schema & Execution Log

- **Observed:** facts returned by the current OS collector or parser, tied to a named source.
- **Derived:** normalized hardware identifiers, candidate relations, hashes and report summaries.
- **Pending:** complete parity between Python and Rust frontends, and any future additional inspection adapter.
- **Unknown:** compatibility, driver health, payload safety, missing metadata and any fact the selected collector cannot provide.

## Safety and product boundary

OPlague does not install, remove, enable, disable or modify drivers; flash firmware; execute package payloads; load inspected DLLs; or certify device compatibility. Read-only inspection remains the default. A hash is an identifier for bytes, not a publisher signature or safety verdict.

## Verification status

Run Python unit tests and the Rust workspace tests/build independently. Windows live PnP collection requires Windows; offline package workflows are separately testable. The Slint desktop surface must not claim parity with Python paths until the corresponding test and adapter evidence exists.

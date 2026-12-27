# Kaskad Native Research Workbench — Folder Command Deck

**Purpose:** inspect canonical Kaskad research records, search one selected source and review provenance/boundaries through the native Windows Workbench.

**Maturity:** native Win32/C11 read-only research workbench. It is not Kaskad Studio, a theorem prover or an interactive proof assistant.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index / Source Library** | Navigate curated canonical records and available source categories | Research index, theory, canonical syntax, claim registry, proof framework, development status and native function catalog |
| **Center — Context Workbench** | Read one selected source and invoke the explicit-file search action | UTF-8 text, current selected path, bounded search query, hit list, line number and search result |
| **Right — Live State, Schema & Execution Log / Inspector** | Explain provenance, evidence class and execution boundaries | Source ID/path, source category, maturity, boundary note, file validity/size result and actual native action result |

## Capability Index

- **Curated source navigation:** opens only entries in the compile-time catalog after root/path validation.
- **Explicit local file:** opens a user-selected file with the native file dialog.
- **Read-only viewer:** displays bounded UTF-8 text; rejects binary, invalid UTF-8 and files above 4 MiB.
- **Selected-file search:** uses the existing C11 `document-search` action on one explicitly selected file.
- **Function catalog:** shows registered functions and distinguishes informational entries from actions accepted by `fa_registry_action_available`.

## Context Workbench

The user must select the source file and provide the query explicitly. The search summary exposes lines read, total hits, stored hits, skipped overlong lines and bounded-buffer results. A too-small result buffer is reported explicitly with the full match count; it is never presented as a complete hit list.

## Live State, Schema & Execution Log

- **Observed:** catalog ID, selected path, file-open/validation result, lines read, hit counts and actual native action result.
- **Derived:** navigation grouping and source-boundary explanations from the catalog record.
- **Pending:** proof kernel, theorem/claim graph service, recursive corpus index, multi-file search, write workflow and Reaper IDE integration.
- **Unknown:** source content not opened, unsupported encodings, binary inputs, unavailable files and any proof/review status not present in canonical records.

## Evidence and mathematics boundary

- Definitions and assumptions are source records; a UI summary is not a replacement for them.
- Claim status comes from the canonical claim registry.
- A proof record carries its own assumptions, dependencies and review state.
- Finite computation is bounded evidence for its declared inputs and procedure, not a proof of a conjecture.
- A source-level or native unit-test result is engineering evidence, not mathematical evidence.

## Safety and host boundary

The application is read-only. No remote repository browsing, recursive corpus indexing, source rewriting, proof verdict generation or theorem-status promotion occurs. The native search contract is explicit-file only, and only the currently registered `document-search` action is executable.

## Verification status

The portable catalog validation, native search tests and function-access tests must be shown from their actual CTest results. The Windows native UI build is separate host evidence. A passing build or test never establishes mathematical truth.

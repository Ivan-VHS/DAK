# Mora Office — DuckOS native workbench v1

**Application ID:** `mora-office`  
**Native action:** `office-suite`  
**Desktop owner:** DAK / Mora  
**Domain policy and workflow owner:** Reaper  
**First host slice:** native Qt 6 workbench

## What is connected now

Mora Office is registered in the existing Mora application catalog and routed through the existing `ApplicationCatalog → nativeActionFor → NativeApps` dispatch path. It does not create another desktop shell or application manager.

The native host slice provides three local workspaces:

- **Writer:** bounded UTF-8 plain-text and Markdown editing with open, save and atomic replacement.
- **Sheets:** a bounded editable grid with CSV import/export, quoted fields, escaped quotes and multiline cell support.
- **Slides:** a simple slide-outline editor with a versioned `mora.office.deck/v1` JSON interchange format.
- **PDF:** user-selected hand-off to the operating system's PDF viewer. The workbench does not edit the PDF.

The current native host uses user-triggered Qt file dialogs and direct `QFile`/`QSaveFile` operations with extension, size and symlink checks. It does **not yet** route file access through DAK VFS, path-policy, snapshot or capability-provider services. The launcher manifest therefore declares no required DAK provider services for this MVP. DAK VFS and capability integration are release blockers, not completed features.

The manifest's sandbox profile and CPU/memory/queue budgets are declarations only; they are not yet enforced by a process sandbox or host resource broker. Do not treat them as security enforcement until provider-side tests demonstrate it.

All local document reads are user initiated and capped at 4 MiB. Symlinks are rejected; writes use `QSaveFile` with direct-write fallback disabled. CSV input is capped at 10,000 cells and 256 Ki characters per field. Decks are capped at 200 slides and 256 Ki characters. The MVP does not execute macros, plugins, shell commands, network sync or hosted AI.

## Explicit non-parity boundary

This branch is a working native workspace foundation, **not a complete Office replacement**. The following are not implemented or certified here:

- DOCX/ODT import and export, rich page layout, review/comments, citations or print-ready publishing.
- XLSX/ODS, formula parser/recalculation, charts, pivot tables, named ranges or spreadsheet compatibility.
- PPTX/ODP import/export, slide masters, themes, presentation rendering, transitions or presenter mode.
- Embedded PDF rendering/editing, form authoring, digital-signature validation or verified redaction.
- Real-time co-authoring, accounts/identity federation, conflict-safe cross-device sync or end-to-end encryption.
- Macro/plugin execution, AI document actions, cloud storage, telemetry or mobile clients.

Unsupported file types are rejected rather than re-saved with a misleading extension. DAK VFS, path policy, snapshots and capability providers are the required integration route for production; this MVP does not claim to use them yet.

## Build and tests

Requirements: CMake 3.21+, C++20 and Qt 6.4 Core/Gui/Widgets.

```sh
cmake -S desktop-native -B build/office -DBUILD_TESTING=ON -DDAK_BUILD_BROWSER=OFF
cmake --build build/office --target dak-desktop dak-office-suite-tests
ctest --test-dir build/office --output-on-failure
```

The office unit test covers the extension allowlist, RFC-style CSV quoting/multiline handling, malformed CSV rejection and versioned deck round-trips. The application catalog test verifies that `mora-office` maps to the native workbench route.

## Release gates still required

Before a public release, integrate and qualify real OOXML/ODF engines; add full PDF 2.0/PDF-A behavior; implement formula semantics; add layout/rendering and accessibility; verify round-trip format fidelity; encrypt local vault data; complete macro and plugin isolation; add autosave/recovery; add Ukrainian-first localization; run fuzzing, malformed-file corpus, performance and soak tests; produce SBOM and license notices; sign platform packages and update metadata; and publish support, migration, privacy and compatibility policies.

The separate Reaper office-suite contract is the source of truth for module ownership, feature IDs and release gates. Feature inventory is not implementation evidence.

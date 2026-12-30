# Kaskad Native Research Workbench

**Status:** native Win32/C11 editable research workbench with separate draft saving; it is not Kaskad Studio or a proof assistant.

## Purpose

The desktop workbench provides a native Windows surface over selected canonical Kaskad research records. The static website remains the publication and navigation layer. Research documents, claim registries and proof records remain authoritative. The workbench edits a private in-memory copy and saves it as a separate user-owned draft; it never writes back to the opened source.

The UI is a three-zone composition: a source Library, a central editable Workbench, and a provenance / boundary Inspector. A compact command deck opens a local text source, searches the saved source/draft, and saves a separate research draft. The layout adapts by hiding the Inspector when the usable central pane becomes too narrow.

## Implementation

| Component | Contract |
|---|---|
| `native/research_workbench/src/win32_main.c` | Win32 controls, file-open/save dialogs, editable source copy, bounded UTF-8 draft writer, layout, rendering and command dispatch |
| `native/research_workbench/src/catalog.c` | Curated source navigation and path validation |
| `native/function_access` | Existing C11 function registry and action availability |
| `native/research_search` | Existing bounded, explicit-file offline search |
| `native/research_workbench/tests/test_catalog.c` | Portable catalog validation test |

The application is built as `kaskad_research_workbench` on Windows. Its UI is native Win32/GDI with the system RichEdit control when available and a standard Edit control fallback. No WebView, JavaScript, browser runtime, remote service or telemetry is introduced.

## Folder Command Deck

The folder-level Capability Index, Context Workbench and Live State / Schema / Execution Log contract is documented in [native/research_workbench/COMMAND_DECK.md](../native/research_workbench/COMMAND_DECK.md). It follows the implemented three-zone Win32 surface and adds no capabilities beyond the current C11 registries.

## Supported operations

- Open a curated source from the Library when the repository root is discoverable.
- Open a local source through the native file dialog.
- Read UTF-8 text into an editable working copy without changing the source file.
- Edit the working copy in the central document pane.
- Save a separate `.md` or `.txt` draft with **SAVE DRAFT**; writes use a same-directory temporary file, flush and atomic replacement. The opened source path is explicitly protected from overwrite.
- Search the selected saved source/draft through the existing `document-search` C action. Search is disabled while edits are unsaved.
- Inspect the actual C11 function registry, routes, maturity labels and native-action availability.

## Keyboard and accessibility behavior

- Search and primary command controls use 44 logical-pixel targets; source-library rows use a taller row height for reliable selection.
- `F5` searches only the currently selected file; `Ctrl+F` focuses and selects the search field; `Ctrl+O` opens the local source picker; `Escape` clears the search output while retaining the selected source.
- The library receives initial keyboard focus. The existing DPI-aware three-zone layout and narrow-window Inspector collapse are preserved.
- The separate Function Access window exposes labelled Search, Matches and Route / Maturity / Boundary zones. `Ctrl+F` focuses search, `Escape` clears it, and `F5` / `Ctrl+Enter` invoke only a selected action accepted by the existing C registry.
- These interaction improvements do not grant new actions, write access, recursive indexing, network access or proof authority.

## Explicit limits

- The viewer rejects binary files, invalid UTF-8 and files above 4 MiB.
- Native search operates on one explicit file; the UI does not recursively index the corpus.
- Search path and query bounds are the existing C API bounds.
- Only actions accepted by `fa_registry_action_available` are executable. The current registry exposes `document-search`; other entries remain informational.
- This target does not implement a proof kernel, theorem verifier, claim-graph service, Reaper IDE or K3 Studio.
- It saves user-owned drafts only; canonical research sources, claim registries and proof records are not edited in place.
- Computational output is never promoted to proof status. The UI displays the source boundary and existing maturity record rather than synthesizing a mathematical verdict.

## Build and test

```sh
cmake -S . -B build/native
cmake --build build/native --parallel
ctest --test-dir build/native/native/research_search --output-on-failure
ctest --test-dir build/native/native/function_access --output-on-failure
ctest --test-dir build/native/native/research_workbench --output-on-failure
```

On Windows, build the desktop target explicitly:

```powershell
cmake -S . -B build/native -A x64
cmake --build build/native --config Release --target kaskad_research_workbench
ctest --test-dir build/native/native/research_workbench -C Release --output-on-failure
```

On non-Windows hosts, the portable catalog and native C-library tests remain buildable; no non-native GUI substitute is created.

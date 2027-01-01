# Kaskad Native Research Workbench

A native Windows desktop surface for reading canonical Kaskad research records and invoking the existing C11 document-search action. The UI is implemented with Win32 controls and GDI; it does not embed a browser or a web runtime.

## Build

From the repository root on Windows with CMake and MSVC:

```powershell
cmake -S . -B build/native -A x64
cmake --build build/native --config Release --target kaskad_research_workbench
ctest --test-dir build/native/native/research_workbench -C Release --output-on-failure
```

The executable is emitted below `build/native/native/research_workbench/Release/` for multi-configuration generators. Single-configuration generators place it below `build/native/native/research_workbench/`.

On non-Windows hosts, CMake builds and tests the portable C11 source catalog; the Win32 executable is intentionally not created.

## Workbench regions

- **Library:** curated links to the research index, K3 theory, canonical syntax, claim registry, proof framework, development status and native function catalog.
- **Workbench:** read-only UTF-8 document view, with local file opening.
- **Inspector:** source, provenance, implementation boundary and currently connected native action details.
- **Command deck:** bounded search over the currently selected file using `fa_registry_execute("document-search", ...)`.

## Execution and evidence boundary

The search action delegates to `kaskad_search_file` and reads one explicitly selected file. The UI does not recursively index the repository, write research documents, access the network, execute arbitrary source, run mathematical proofs or infer a claim's epistemic status. Only registry actions that pass `fa_registry_action_available` are considered connected; the existing registry currently connects `document-search`.

The viewer accepts UTF-8 text up to 4 MiB, rejects binary and invalid UTF-8 input, and is read-only. Search query and path bounds are inherited from the native C API. Search results are limited to the native action's stored hit count.

## Design and accessibility

The composition follows the attached three-zone VHS-MATLAB reference structurally, adapted to Kaskad's Jade / Obsidian research identity and restrained gold accents. Frequent actions are labelled; the source list and controls are keyboard reachable; F5 invokes the current search; the window reflows when the inspector is hidden at constrained widths; reduced-motion is not needed for decorative continuous animation because the UI has no ambient animation. DPI awareness uses Per-Monitor V2 when available with a system-aware fallback.

The static research website remains a separate publication and navigation surface. This desktop workbench is a read-only local research tool, not Kaskad Studio, an IDE, a proof assistant or a replacement for the canonical research documents.

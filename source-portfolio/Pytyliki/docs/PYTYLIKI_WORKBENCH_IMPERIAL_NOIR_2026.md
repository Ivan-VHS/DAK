# Pytyliki Workbench — Imperial Noir Desktop Redesign (2026)

## Intent

The Workbench receives a single, consistent visual language built from the repository's IVHS black / white / yellow semantic palette and UTS-30 typography guidance. The chosen character is **Imperial Noir**: monolithic, industrial, austere, precise, monumental, geometric, polished and restrained. The interface uses a high-contrast black canvas, quiet graphite cards, white information text and a focused Solar Punch yellow accent.

This is a redesign of the existing supported desktop adapter in `desktop/pytyliki_desktop.py`. It does not replace the C11 measurement engine, broaden CLI permissions or claim that every project subsystem is available from the desktop app.

## Window inventory

The product has **one main application window**. Navigation changes the content of that window; it never opens duplicate workbench windows.

| Surface | Count | Role |
|---|---:|---|
| Main Workbench window | 1 | Persistent shell, navigation, global actions and status |
| In-window work areas | 7 | Overview, Processor, Measurements, Reports, Console, Capabilities, Settings |
| Open / Save dialogs | 2 | Native file selection for reports |
| Repeat configuration dialog | 1 | Existing menu action, bounded to 1–10 |
| About dialog | 1 | Product purpose and safety boundary |

The seven work areas are pages inside the main window, not seven separate top-level windows.

## Work areas and functions

1. **Overview** — current session facts, quick links and the two supported native tasks.
2. **Processor** — the last captured CPU identity, architecture, logical processor count, memory facts and ISA flags. Missing fields are shown as unavailable rather than inferred.
3. **Measurements** — repeat configuration, workload description, warm-up semantics, measured-run table, checksums and integrity status.
4. **Reports** — open JSON / TXT / LOG, inspect JSON, save valid JSON and copy the report.
5. **Console** — native command line, stdout, stderr, copy, select all and clear journal.
6. **Capabilities** — implemented desktop adapter operations and explicit product / backend boundaries.
7. **Settings** — current-session repeat count, CLI discovery and visual system information.

The established menu actions remain available: open report, save report, exit, copy selection, select all, copy report JSON, navigate to recent output, focus the console, run the measurement suite, capture processor profile, clear the journal, configure repeat count and open About.

## Backend truth and safety

The supported desktop adapter exposes exactly the native Workbench operations documented by the repository:

- `--profile --json` — read-only processor profile.
- `--suite --repeat 1..10 --json` — bounded CPU, memory and matrix suite.

The default repeat count remains 3. The old desktop UI allowed 1–20 in its dialog, while `src/workbench_cli.c` accepts only 1–10; the redesigned UI now enforces the native range in the setting control, dialog and execution path.

The CLI does not publish a live completion percentage. The UI therefore reports the real running / completed / failed state and does not fabricate a percentage or simulated telemetry.

The desktop app remains read-only with respect to firmware, voltage, clock settings, drivers, devices and system-wide scheduling / affinity. Other subsystems in the repository are not presented as active Workbench actions unless a supported desktop backend is actually connected.

## Visual and interaction system

- **Palette:** Obsidian Ink `#050505`, Carbon Signal `#141414`, Asphalt Core `#1F1F1F`, Pure Chalk `#FFFFFF`, Sandstone Cream `#F5EED6`, Solar Punch `#FFE600`.
- **Geometry:** 4 px base rhythm with 8 / 12 / 16 / 24 px layout steps; clear rectangular cards and separators.
- **Typography:** Segoe UI for native controls and Cascadia Mono for IDs, commands, technical labels and measured values. These are local Windows-friendly faces; no network fonts or bundled font binaries are required.
- **Hierarchy:** one primary work surface, persistent left navigation, contextual page title, two global task actions and a clear session status footer.
- **Status:** state is conveyed by text and layout as well as colour. Missing CLI, missing report, successful completion and process failure remain distinct.
- **Input:** keyboard shortcuts remain available for open, save, copy, select all, profile refresh and measurement launch.

## Verification performed

- Python source compiles with `py_compile`.
- Tkinter shell instantiates under a virtual X display.
- All seven work areas render and navigate.
- A local stub CLI was used to exercise the asynchronous subprocess handoff, JSON profile parsing, measurement parsing and report state. This validates the UI adapter path, not the actual C11 binary.
- The real native package smoke test remains the responsibility of the Windows desktop build workflow, where the bundled C11 executable is available.

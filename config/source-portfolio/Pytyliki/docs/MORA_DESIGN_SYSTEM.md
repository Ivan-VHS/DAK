# MORA · Pytyliki Processor Lab

Pytyliki uses MORA 2026 for the Win32 workstation. The surface language is dense and tactile, while measurements remain calm, exact and easy to compare.

## Screens and component hierarchy

- **Processor Lab:** processor identity, topology, memory, supported ISA and source-of-truth provenance.
- **Benchmark Desk:** bounded CPU, memory and matrix suites; run status, warm-up/repeat controls, checksum/integrity and explicit result units.
- **Diagnostics:** static source diagnostics and QCS checks; inspected code is not executed or rewritten.
- **Memory & Numerics:** bounded native memory views, arenas, pools and numerical tools.
- **Audio Lab:** local-buffer DSP analysis and audio evidence only.
- **Evidence / Reports:** TRACE history, compatible-run comparison and JSON export.

The existing C11 core owns measurements and typed result records. The Win32 layer owns window composition, native controls, DPI handling, keyboard actions and display state. Theme adapters are presentation-only and cannot call hardware, worker, benchmark or DSP functions.

## MORA Light / Dark

The common base is smoked charcoal / warm porcelain, walnut headers, brushed-gold actions and a cool muted telemetry signal. Product telemetry keeps its cyan identity; it is not reused as a decorative status color. Statuses always show a word and a shape as well as color.

The workbench uses the 8 px grid, 44 px minimum targets, two-pixel focus, stable Consolas output and visible pressed/hover states. Native DPI behavior and text scaling remain OS-controlled.

## Motion and safety

Uptown easing is limited to navigation, selection and non-critical panel transitions. No bounce, blur or animated easing is applied to processor measurement, benchmark, memory, DSP or source-validation paths. Reduced-motion and eco-visual settings remain available.

## Verification

Build and run the existing C11 / Win32 test targets, especially `test_ui_ux_40026`, core/benchmark tests and the native desktop build. The color token update does not change benchmark parameters, CPU feature detection, evidence identity, DSP buffers or the read-only source-review boundary.

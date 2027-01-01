# Pytyliki — Native UI/UX Standard 2026

## Product surface
Pytyliki is a native desktop processor-inspection and bounded-measurement workbench. The existing Tkinter/ttk desktop is the canonical UI; the CLI remains the source of verified measurements. The workbench must stay read-only and must never expose firmware, voltage, clock, affinity, scheduling, or device mutation controls.

## Visual system — IVHS Triad 22
Use a light-first composition: Bright Ivory (#FCFBF7) page, Pure Chalk surfaces (#FFFFFF), Alabaster Card (#F2F2F0), Pitch Black text (#0A0A0A), Iron Fog secondary text (#4A4A4A), Silver Hairline borders (#D4D4D4), Solar Punch actions (#FFE600), Lemon Mist selection (#FFF9B0). Yellow surfaces always use dark text. Keep terminal/report output on a deliberate dark surface with white text and yellow caret/selection; never recolor measured values or domain evidence for branding.

## Information architecture
1. Overview / host profile: show machine identity, detected processor and capability summary.
2. Measurements: bounded benchmark suite, repeat count and explicit workload description.
3. Evidence: raw result, provenance, timestamp, repeat statistics and JSON export.
4. Settings: output path, text scale, reduced motion and appearance.

## Interaction contract
- The primary action is “Inspect processor”; measurement execution is a separate, clearly labelled action.
- Show the exact operation and read-only scope before execution. Disable duplicate run actions while a worker is active; expose cancellation only where the worker supports it.
- Keep CLI discovery errors actionable (build target, configure path, retry).
- Do not display a benchmark score as a universal hardware ranking. Preserve the source/run context and uncertainty.
- Every interactive control has an accessible name; keyboard operation and visible focus are mandatory.

## Native implementation
Keep Python 3 + Tkinter/ttk and the current queue/worker bridge. UI callbacks stay on the UI thread; subprocess work stays off it. Do not introduce a webview or Electron shell.

## Acceptance checks
Run Python syntax checks, native CLI smoke tests, worker success/failure/timeout tests, JSON round-trip tests, keyboard-only navigation, and 200% text scaling. Check AA text contrast (4.5:1) on actual surfaces and verify reduced-motion behaviour.

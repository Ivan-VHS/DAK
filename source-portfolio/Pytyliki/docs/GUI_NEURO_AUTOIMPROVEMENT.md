# GUI Neuro-Autoimprovement — Ivan-VHS/Pytyliki

## Purpose

Pytyliki's desktop is a native Win32 shell over a portable C11 core. Keep the GUI independent of hardware discovery and measurement logic. Apply DPI and accessibility policy to the Win32 surface without changing the read-only nature of hardware inspection.

## Closed-loop engineering cycle

1. **Observe:** inspect repository contracts, the actual UI entry points, tests, platform constraints and recent regressions.
2. **Measure:** record reproducible baselines for responsiveness, accessibility, startup, memory and visual consistency where the project exposes those measurements.
3. **Diagnose:** connect each proposed change to a concrete defect or measurable opportunity; do not invent a requirement from aesthetic preference alone.
4. **Propose:** describe expected benefit, affected files, compatibility impact, risk and rollback before editing.
5. **Sandbox:** keep generated patches in a feature branch and a bounded worktree; never run untrusted scripts or install external packages as part of an analysis pass.
6. **Validate:** run the relevant local checks and let repository CI verify platform-specific behavior.
7. **Review:** require human review before merge; no autonomous main-branch writes or automatic merge.
8. **Learn:** keep evidence-backed lessons and update the profile only through a reviewed change.

## Repository-specific surfaces

- \`src/win_gui.c\`
- \`src/ui_ux_policy.h\`
- \`src/mora_theme.h\`
- \`tests/test_ui_ux_40026.c\`

## UI architecture and decomposition contract

### Ownership boundaries

- **View:** Win32 window creation, controls, layout, focus, accessible names and rendering. It does not run benchmarks or own processor / device policy.
- **Controller:** translates \`WM_COMMAND\` and other window messages into typed workstation actions and explicit screen-state updates.
- **Services:** existing C11 core, processor, metric registry, embedded-profile and report operations are called through narrow interfaces. They do not depend on \`HWND\`.
- **Portable core:** owns processor discovery, measurement, comparison and CLI behavior. The native GUI is only one adapter over those capabilities.

Use a small composition boundary to assemble the service table and UI controller. Prefer explicit C structs and function pointers over a global service locator. Keep mutable window state owned by the window instance; avoid adding new process-wide state when a value belongs to one dialog or one control.

### Current structural pressure

\`src/win_gui.c\` is a 507-line Win32 translation unit that currently mixes theme colors, DPI setup, motion preferences, dialog procedures, workstation commands, layout and the main window procedure.

The intended decomposition is responsibility-based, not a generic UI framework:

- main window and lifecycle;
- semantic theme / DPI / accessibility adapter;
- motion-settings dialog;
- workstation command controller;
- screen-state and bounded log presentation.

Any new source/header path must be added explicitly to \`gui-neuro-profile.v1.json\` and its validator in the same reviewed change. Keep the portable CLI and C11 core independent of Win32 headers.

### Data and effect flow

The controller receives a user action, calls one service operation, then publishes a bounded result to the view. Long measurements must not execute inside a window procedure. Status must distinguish unavailable, running, completed, failed and cancelled work; logs must remain bounded and selectable.

### Non-negotiable boundaries

- UI remains read-only with respect to hardware inventory and measurement.
- No GUI action may silently install drivers, write firmware, change devices or mutate system configuration.
- No DSP / processor computation is moved into paint, layout or input handlers.
- All Win32 handles, brushes, fonts and child windows have explicit ownership and cleanup.
- Preserve portable C11 build behavior on non-Windows platforms.

### Verification

- CMake build and CTest on Windows and Linux.
- UI policy tests for contrast, target sizing and DPI scaling.
- Win32 smoke tests for focus, keyboard traversal, dialog close / Escape and resource lifetime.
- ASan/UBSan core tests remain independent of the Win32 front end.

## Allowed and protected scope

The machine-readable source of truth is \`gui-neuro-profile.v1.json\`. Changes outside \`allowed_write_paths\` are rejected by the profile gate. \`protected_write_paths\` always win over allow rules.

## Acceptance gates

- CMake build and CTest on Windows and Linux
- Win32 DPI, keyboard focus and sizing review
- C11 UI policy regression tests
- ASan/UBSan core tests remain green

## Visual identity extension — Imperial Noir & Glass

The native workstation may use the portfolio's Imperial Noir material layer: near-black workspace (`#050505`), shell (`#070707`), opaque data/log surfaces (`#101010`), white text, restrained graphite borders and Signal Gold (`#FFD700`) for primary action, focus and selected state. Diagnostic meaning remains semantic; existing blue/white/red states are not replaced, and colour never substitutes for a label or result state.

Use glass only for transient shell framing and compact context cards. Keep CPU measurements, benchmark output, identifiers, logs and tables opaque. A solid fallback is mandatory when native backdrop material is unavailable. Use a single thin gold edge on the active surface rather than outlining every card. Do not add ambient animation to measurement controls or imply live telemetry that is not produced by the native backend.

The reference contributes hierarchy and material treatment, not a media-player layout: the device/processor work surface remains primary, with contextual details and actions close to the selected object. Preserve Win32 DPI, keyboard focus, 44 px targets, read-only discovery and bounded measurement semantics.

## Success measures

- DPI-scaled logical dimensions without layout overflow
- WCAG contrast checks remain passing
- UI changes do not modify hardware discovery or measurement semantics
- resource handles are released on all paths

## Safety and privacy

- The validator is a policy gate, not an AI model. It does not train, call or claim to execute a neural network.
- A model may be used only through an explicitly configured operator-approved runtime. External transfer of source, user data, audio, driver packages or secrets is denied by default.
- Telemetry is disabled. Local logs must omit secrets and personal data.
- Keep user-facing state reversible. Never silently rewrite project data, presets, packages, firmware, drivers or settings.
- No generated patch bypasses tests, code review, ownership rules or CI.
- If a profile surface is unavailable or a required check cannot run, report the limitation instead of treating it as a pass.

## Running the gate

\`\`\`sh
node tools/validate_gui_neuro_profile.mjs
\`\`\`

For pull requests, CI also checks every changed path against the repository's allowlist and protected-path list.

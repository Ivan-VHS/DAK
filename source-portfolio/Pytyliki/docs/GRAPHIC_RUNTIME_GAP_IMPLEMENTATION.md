# Graphic Runtime Gap Implementation — Pytyliki

## Scope
Pytyliki is a C11/native systems and language project, not a mobile application shell. Its graphic work must remain inside the existing Win32/native diagnostic and developer-tool boundary. Do not add a parallel mobile OS UI or claim browser telemetry is hardware telemetry.

## Read-before-write findings
- Canonical visual contract: `docs/visual-system.v1.json`.
- Existing presentation surfaces: `src/win_gui.c`, `src/ui_theme.h`, `src/ui_ux_policy.h`.
- Existing visual documentation and validation: `docs/DAK_DESIGN_CANON.md`, `docs/UI_UX_SYSTEM.md`, `tools/validate_visual_canon.py`.
- Native adapter in the visual contract: C11 / Win32.

## Missing implementation targets
1. Convert the existing policy/theme headers into a documented, typed semantic token contract without duplicating token ownership.
2. Establish a single native component contract for diagnostic panels, metric rows, status indicators, empty/error states and keyboard focus.
3. Bind every displayed metric to the existing diagnostic result model; label synthetic/demo values.
4. Add high-DPI, text-scale, narrow-window and keyboard-navigation checks to the Win32 presentation path.
5. Extend visual tests to verify status is not color-only, focus visibility, token parity and stable layout under long identifiers.
6. Keep language/compiler/runtime code independent of presentation dependencies.

## Acceptance evidence
- Native build and existing tests pass.
- UI-specific tests exercise real component state and diagnostic models.
- No mobile-only shell is introduced into the C11 core.
- Documentation records native limitations and test commands actually run.

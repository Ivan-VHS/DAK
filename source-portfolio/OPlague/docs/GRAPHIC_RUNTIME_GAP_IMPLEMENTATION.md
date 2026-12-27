# Graphic Runtime Gap Implementation — OPlague

## Scope
OPlague owns package/module and device-driver management. The current primary UI is Slint/Tk-oriented desktop workbench; this specification does not assert that a production mobile client already exists.

## Read-before-write findings
- Existing design system: `docs/DESIGN_SYSTEM.md` (Tri-Color Duck UI).
- Existing native UI: `apps/desktop/ui/app.slint` and `ui/app.slint`.
- Existing theme/motion code: `ui_theme.py`, `tools/ui_theme.py`, `ui_motion.py`, `tools/game_optimizer_ui.py`.
- Existing test coverage: `tests/test_ui_theme.py`, `tests/test_ui_motion.py`.

## Missing implementation targets
1. Centralize Slint, Tk and browser-demo token mapping around the canonical Duck UI semantics; keep the product's white/cobalt/red identity rather than replacing it with another repo's palette.
2. Componentize inventory tables, package cards, trust/signature badges, verification results, task queue, inspector, confirmation dialog and recovery/error panels.
3. Implement responsive information architecture for compact touch layouts: dashboard → registry/search → package detail → install/verify/update queue. Mobile commands must not bypass existing package lifecycle APIs.
4. Make installation, verification and driver actions show actual service states; unavailable/native actions must show explicit capability messages, never fake success.
5. Extend accessibility and interaction tests: keyboard focus, 44 px touch targets, filter/search, drawer/dialog state, reduced motion, long package identifiers and offline/error recovery.
6. Keep telemetry tied to real provider data; simulation labels are mandatory for demo-only device data.

## Acceptance evidence
- Native UI compiles with existing Slint/Tk targets.
- Tests cover package workflow transitions and all interactive controls.
- Mobile/browser demonstration is clearly separated from privileged driver installation.

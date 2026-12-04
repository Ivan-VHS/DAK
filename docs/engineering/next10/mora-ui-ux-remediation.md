# NEXT-10 — MORA UI/UX remediation

**Repository:** Ivan-VHS/DAK  
**Branch:** feature/mora-ui-ux-remediation  
**Scope:** MORA desktop shell, Jora Formula Studio, host routes and UI contracts.

## Known / Inferred / Unknown

- **Known:** the host previously routed to missing `mora/*` shell files while the active shell lived in `ecosystem/mora/`.
- **Known:** `app.js` referenced a missing category module, an undeclared accent constant and a missing Jora module.
- **Known:** the theme loader expected a one-palette schema, although the user-facing product requires MORA Dark and MORA Light.
- **Known:** static Wi-Fi/battery readings were displayed without a telemetry provider; the service-worker precache named absent assets.
- **Inferred:** layered CSS overrides make a scoped final semantic layer safer than wholesale rewriting.
- **Unknown:** actual rendering on physical touch devices, browser zoom and OS-level text scaling requires browser/device validation.

## Ten-stage rolling plan

| # | Deliverable | Acceptance gate | Status |
|---:|---|---|---|
| 1 | Repair host routing and missing module references | All shell routes map to existing files; no dangling import | Implemented; tests added |
| 2 | Restore deterministic Jora composition | Current UI API and legacy parser tests import one module | Implemented; verify |
| 3 | Unify MORA Light/Dark schema and persistence | Both palettes validate and Control toggles modes | Implemented; verify |
| 4 | Normalize typography, contrast and control targets | 16 px base; semantic status colors; 44 px actions | Implemented; verify |
| 5 | Remove fabricated device status | No static battery/connectivity claims | Implemented |
| 6 | Rework Jora form presentation | Grouped fieldsets, responsive settings, status preview, export gate | Implemented; browser verify |
| 7 | Repair offline precache and reduced-effects preferences | Every cached URL exists; Reduced Motion/Transparency work | Implemented; verify |
| 8 | Add route, UI and Jora regression tests | Python and Node tests cover these contracts | Added; run |
| 9 | Align MORA design and desktop docs | Canonical paths and theme names are consistent | Implemented |
| 10 | Review diff and browser/CI evidence | No unintended changes; exact checks and gaps reported | Pending |

## Risks and mitigations

- Keep legacy Jora parser exports until compatibility callers are migrated.
- Existing CSS is layered; keep overrides scoped and avoid rewriting unrelated application surfaces.
- Playwright/Chromium may be unavailable locally; use CI and report device-level checks as unverified until actually run.

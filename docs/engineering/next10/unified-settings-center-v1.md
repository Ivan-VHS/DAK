# Unified DAK Settings Center v1 — NEXT-10 forecast

**Task:** Integrate the 13-domain operating-system settings specification into the canonical Mora desktop.
**Branch:** `feat/unified-settings-center-v1`
**Acceptance outcome:** A discoverable, searchable Settings application with profile-aware draft/apply/reset, transparent scope and maturity labels, bounded local persistence, import/export and regression coverage. The native C contract must define settings-scope precedence without claiming that missing hardware providers are implemented.

## Known / Inferred / Unknown

- **Known:** `ecosystem/mora/index.html`, `app.js`, `core.js`, `styles.css` and `service-worker.js` form the canonical browser shell in the current tree. `Control` is currently a small shell-preferences panel.
- **Known:** The repository requires versioned bounded contracts, meaningful C implementation anchors and regression tests for executable changes. The CMake project uses C11 and CTest.
- **Known:** The provided specification defines 13 domains, four scopes, parameter metadata, search, dependency disclosure, safe rollback, export/import and GUI/CLI/config parity.
- **Inferred:** The browser Mora settings store can own user/profile preferences, while machine, driver, firmware, policy and kernel writes require a separately authorized native provider.
- **Unknown:** A live privileged settings broker and target hardware providers are not available in the inspected Mora browser integration. Their presence must not be inferred from the settings UI.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect repository guidance, Mora shell, current Control panel, tests and CMake targets. | Read `AGENTS.md`, NEXT-10, relevant sources and current branch tree. | Repository has multiple legacy shells; target canonical `ecosystem/mora`. | High | Verified |
| 2 | Define settings data contract: stable IDs, four scopes, source/maturity labels, bounded profile persistence and precedence rules. | Settings catalog covers all 13 domain IDs; unsupported native effects are not exposed as applied. | Avoid a misleading "settings control" surface with no provider. | High | Complete |
| 3 | Implement isolated Settings Center module with search, categories, profiles, editable drafts, validation, reset, history and JSON portability. | Unit tests for catalog completeness, validation, search, migration, import rejection and rollback. | Keep all user-generated text escaped and bound storage size/history. | High | Complete |
| 4 | Integrate the new app into Mora registry, home tile, top status shortcut and AI app-intent allowlist; preserve Control. | Opening from every entry point works; app registry tests pass. | Preserve existing app IDs and old preferences. | High | Complete |
| 5 | Add responsive, keyboard-accessible styling and explicit per-setting scope/maturity/source labels. | Viewport, semantic controls, focus and reduced-motion checks. | Large category count can overwhelm small displays; use compact navigation/search. | Medium | Added; CI pending |
| 6 | Add a DAK-owned C11 settings-scope resolver and bounded integer contract. | CTest proves policy > machine > user/session > app/profile precedence, rejects invalid scopes and ranges. | Keep contract pure and host-testable; do not wire privileged system writes. | High | Predicted |
| 7 | Add focused browser and C regression coverage. | Run Mora Node tests and CMake target tests; malformed imports and profile values fail closed. | Existing test suite may have unrelated environment failures; report separately. | Medium | Predicted |
| 8 | Add offline-cache and policy registry integration. | Service worker pre-caches settings module; system policy describes actual maturity and boundaries. | Cache version must change to prevent stale clients. | High | Predicted |
| 9 | Document domain coverage, persistence location, native-provider gaps and verification commands. | Docs match code and distinguish implemented, profile-only and blocked actions. | Existing deep-settings document describes a separate Python surface not present in the inspected file tree; avoid claiming parity. | Medium | Predicted |
| 10 | Review full diff, run narrow and repository checks, record exact results and refresh forecast. | GitHub branch diff, test output and status report. | CI/hardware-specific tests may not be runnable locally. | High | Predicted |

## Implementation boundaries

- The Settings Center persists a bounded, versioned user/profile document in the current browser profile. It does not write machine-wide configuration.
- Policy-managed values are read-only and take precedence over lower scopes.
- Native/hardware options may be editable as desired profile values only; their UI must state when no provider applies them.
- Theme remains within DAK's black / white / yellow design contract.
- Existing boot, kernel, driver ABI and native desktop ownership remain unchanged.

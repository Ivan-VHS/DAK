# Mora System Application Suite — NEXT-10

**Task:** adapt the ten supplied Mora v3 screens to DAK.  
**Branch:** `feat/mora-system-app-suite-v1`  
**Scope:** browser-hosted Mora panels, additive suite manifest, C11 catalogue route validator, tests and operator documentation.

## Known / Inferred / Unknown

- **Known:** DAK has a browser desktop at `desktop/`, canonical app catalogue at `mora/apps.json`, Qt host shell at `mora/native/main.cpp`, C11 root build and black/white/gold visual contract.
- **Known:** existing catalogue identifies Kavun and SetupUP; native process launch for catalogue entries is not implemented.
- **Inferred:** supplied image specifies a desired product surface, not evidence that package installation, remote storage, hardware telemetry or native kernel desktop already exists.
- **Unknown:** native sandbox/process services, remote cloud provider, package repository and privileged system telemetry are not connected to the browser shell.

## Rolling ten-stage horizon

| # | Outcome / dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect shell, registry, architecture and UI contracts | AGENTS, architecture, continuity, NEXT-10 and actual entry points read | Extend existing shell | High | Verified |
| 2 | Define additive ten-screen registry and strict route contract | Ten unique IDs; safe routes; preserve existing IDs | Avoid collision with canonical catalogue | High | Ready |
| 3 | Implement JS contract helpers and standalone suite tests | Tests for routes, allow-list, workspaces and snapshots | Reject invalid local data | High | Predicted |
| 4 | Implement ten responsive panels and shell navigation | Open/close and panel-specific flows work | Browser API differences | Medium | Predicted |
| 5 | Add C11 route validator | Accept legacy/new routes; reject traversal, mismatch and nulls | No native process launching | High | Predicted |
| 6 | Integrate validator into native Mora and CMake | Native target links C library; duplicates rejected | Qt SDK may be unavailable | Medium | Predicted |
| 7 | Accessibility and responsive verification | Keyboard, 44px controls, narrow widths, reduced motion, contrast | File APIs are browser dependent | Medium | Predicted |
| 8 | Run focused JS/C11 and root build checks | Exact command output and CI status recorded | Separate unrelated base failures | Medium | Predicted |
| 9 | Reconcile docs and task manifest | Docs match implemented limits and evidence | No native execution claims | High | Predicted |
| 10 | Review, commit branch and open PR | Commit SHA, PR URL, changed paths and CI | Do not self-merge/bypass protections | High | Predicted |

## Reforecast notes

Inspection found a mismatch between the current `mora/apps.json` (schema 1.4, 33 entries) and a pre-existing category test referencing a 1.5/category-registry layout. This task avoids rewriting that separate registry migration. The new file is an additive adapter manifest; Kavun and SetupUP retain their canonical identities.

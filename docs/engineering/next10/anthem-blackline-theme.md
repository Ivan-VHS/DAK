# DAK ANTHEM BLACKLINE theme integration — NEXT-10

**Branch:** `feat/anthem-blackline-theme`  
**Scope:** DAK ANTHEM mobile PWA, with BLACKLINE as its visual language. No MORA desktop, kernel, native-host, ABI or privileged-service changes.

## Known / Inferred / Unknown

- **Known:** `mobile-dak/manifest.webmanifest` starts the installed PWA at `blackline.html`; `mobile-dak/README.md` identifies BLACKLINE as the DAK ANTHEM interface language. Shared tokens live at `mobile/anthem.tokens.css`. The four primary modules already exist in the app catalogue.
- **Inferred:** The supplied graphite / ivory / red / olive instrument-panel reference should become the canonical BLACKLINE palette and be shared by both PWA entry pages.
- **Unknown:** No native metrics, storage, evidence or command-execution provider is connected. These values remain unavailable or explicitly simulated.

## Outcome and invariants

Apply the supplied visual reference to the actual PWA entry page and fallback index using shared, offline-capable tokens. Preserve touch targets, keyboard focus, contrast, reduced-motion behavior, local-only settings and honest capability boundaries. No external font fetch or new runtime dependency.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Confirm product boundary and launch path | Read visual spec, mobile docs and manifest; confirm `start_url` | If launch path differs, follow manifest | High | Verified |
| 2 | Define BLACKLINE semantic palette and component tokens | Update shared tokens; inspect all semantic values | Preserve neutral text contrast and separate red / olive / amber | High | Verified |
| 3 | Apply shared visual layer to the real launch page | Link tokens and local theme CSS from `blackline.html` | Keep DOM and local bridge contract intact | High | Implemented |
| 4 | Align fallback PWA index | Load same token/theme layer from `index.html` | Preserve app navigation IDs | High | Implemented |
| 5 | Add Command / Archive / Evidence / Terminal hierarchy | Modules show truthful local / unavailable states | No fabricated metrics, events, files or command execution | High | Implemented |
| 6 | Make offline install cache complete | Cache shared token file and theme stylesheet | Same-origin parent path; verify cache entries | Medium | Implemented |
| 7 | Update visual-system documentation and concept palette | Spec and artwork use the canonical palette | Avoid modifying MORA / desktop visual system | High | Implemented |
| 8 | Add regression coverage | Node tests assert launch path, tokens, assets, motion and provider boundaries | Static contract tests do not replace device testing | High | Implemented |
| 9 | Run checks and inspect resulting diff | `npm test`, JS syntax, asset references, diff review | Isolate pre-existing failures if any | Medium | In progress |
| 10 | Review integration and deliver | Confirm only DAK ANTHEM mobile surfaces changed; report gaps | Do not merge/deploy without CI evidence | High | Predicted |

## Progress log

- Reconnaissance verified the manifest launch path, shared tokens, design contract, PWA asset cache and local-preview boundaries.
- Implemented the BLACKLINE token palette and shared presentation layer, aligned both PWA entry points, added truthful module views, updated the concept palette and added regression tests.
- Local connector-side static verification: BLACKLINE inline script, app.js and service-worker JavaScript parse; both PWA pages link shared tokens/theme; offline cache includes both assets; no Google Fonts import remains; module/provider-boundary markers, reduced-motion, contrast and 44px touch-target tokens are present.
- Added a C11 native BLACKLINE palette API without changing the existing continuum-state ABI; it returns dark/light semantic palettes and validates RGB bounds, WCAG text contrast and minimum touch-target sizing. Native CTest and Node cross-layer checks are now wired into CI.
- The PR now includes a dedicated `DAK ANTHEM Mobile` web-contract step for the Node regression test and a strict standalone `cc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror` compile/run of the native palette test.
- The earlier mobile workflow run passed `web-contract`; `native-core`, `android-debug` and `desktop-mora` failed before reaching the new visual-contract checks due existing repository / toolchain issues. A newer workflow run is pending for the updated branch.
- The exact C11 validator implementation and its four native test groups compiled locally with `-Werror` and passed. The Node/browser job and full GitHub workflow are still queued; no device screenshot is claimed.

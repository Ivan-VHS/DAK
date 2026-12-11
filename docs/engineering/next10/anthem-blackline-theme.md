# DAK ANTHEM BLACKLINE theme integration — NEXT-10

**Branch:** `feat/anthem-blackline-theme`  
**Scope:** DAK ANTHEM mobile PWA, with BLACKLINE as its visual language. No Mora desktop, kernel, native-host, ABI or privileged-service changes.

## Known / Inferred / Unknown

- **Known:** `mobile-dak/manifest.webmanifest` starts the installed PWA at `blackline.html`; `mobile-dak/README.md` identifies BLACKLINE as the DAK ANTHEM interface language. The shared token source is `mobile/anthem.tokens.css`. The standalone page already models Command, Archive, Evidence and Terminal as safe local-preview surfaces.
- **Inferred:** The supplied graphite / ivory / red / olive instrument-panel reference should become the canonical BLACKLINE palette and be shared by both PWA entry pages.
- **Unknown:** No native metrics, storage, evidence or command-execution provider is connected. All such values must remain unavailable or explicitly simulated; this task must not imply otherwise.

## Outcome and invariants

Apply the supplied visual reference to the actual PWA entry page and fallback index using shared, offline-capable tokens. Preserve touch targets, keyboard focus, contrast, reduced-motion behavior, local-only settings and honest capability boundaries. No external font fetch or new runtime dependency.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Confirm product boundary and launch path | Read visual spec, mobile docs and manifest; confirm `start_url` | If launch path differs, follow manifest | High | Verified |
| 2 | Define BLACKLINE semantic palette and component tokens | Update shared tokens; lint/read palette values | Preserve neutral text contrast and separate semantic red/olive/amber | High | Ready |
| 3 | Apply the shared visual layer to the real launch page | Link tokens and local theme CSS from `blackline.html` | Keep current DOM and local bridge contract intact | High | Predicted |
| 4 | Align fallback PWA index | Load the same token/theme layer from `index.html` | Keep existing IDs and app navigation behavior | High | Predicted |
| 5 | Add the Command / Archive / Evidence / Terminal hierarchy | Existing local app panels and capability labels remain truthful | Avoid fabricated metrics or live command execution | High | Predicted |
| 6 | Make offline install cache complete | Cache the shared token file and theme stylesheet | Cross-directory same-origin URL; verify exact URL resolution | Medium | Predicted |
| 7 | Update visual-system documentation | Document palette, geometry, typography and semantic state usage | Keep existing accessibility and product boundaries | High | Predicted |
| 8 | Add regression coverage | Assert start page, shared tokens, theme linkage, no external fonts, reduced motion and honest unavailable states | Test static assets without adding browser dependencies | High | Predicted |
| 9 | Run checks and inspect resulting diff | `npm test`, JS syntax checks, link/cache path checks, diff review | If full suite has pre-existing failures, isolate and report | Medium | Predicted |
| 10 | Review integration and deliver | Confirm only DAK ANTHEM mobile surfaces changed; report verified gaps | Do not merge/deploy without CI evidence | High | Predicted |

## Progress log

- Reconnaissance: verified the manifest launch path, source tokens, design contract, PWA asset cache and existing app preview boundaries.
- No implementation or test result is claimed yet.

# DAK Visual Asset and Screenshot Audit — 2026-12

**Repository:** `Ivan-VHS/DAK`  
**Audited ref:** `main`  
**Date:** 2026-12-04  
**Scope selected:** DAK desktop / Mora browser shell and repository-level visual assets. DAK ANTHEM mobile and federated project workbenches were inventoried as separate visual scopes, not redesigned.

## Executive result

The repository contains **42 tracked visual assets**: 34 SVG files, four WebP previews and four PNG screenshots. The four root README WebP previews were visually inspected. Nine SVGs belonging to the root brand/README, Mora icon and mobile concept were source-checked for basic structure.

The audit is **not a completed visual refresh**. No production assets were replaced and no new screenshot is presented as evidence. The current Mora runtime cannot yet be started through its documented host path, and the candidate browser entry point has unresolved source dependencies. Capture before resolving those issues would produce a 404, a failed module load or an incomplete frame rather than a truthful screenshot.

The target repository was inferred from the supplied brief's DAK Desktop reference and available repository access. The DAK ANTHEM mobile identity is explicitly kept out of the desktop redesign scope.

## Findings requiring attention

### 1. Runtime and screenshot blockers

| Finding | Evidence in `main` | Impact |
|---|---|---|
| The documented host route points to a missing entry page | `mora_host.py` maps `/mora/` to `ROOT/mora/index.html`; the tracked `mora/` directory contains only `apps.json` | The documented `python mora_host.py` flow cannot serve the expected desktop page |
| Candidate Mora browser entry point references missing files | `ecosystem/mora/index.html` references `news-feed.css`; that file is absent from the repository tree | Browser stylesheet request fails |
| Candidate Mora app imports missing modules | `ecosystem/mora/app.js` imports `./category-shell.js` and `./jora.js`; neither exists in the tracked tree | ES module graph cannot complete |
| Candidate app definitions reference an undefined identifier | `ecosystem/mora/app.js` declares `DAK_ACCENT`, while app definitions use `DUCK_ACCENT` | Module evaluation raises a reference error |
| Bash preview launcher has malformed port interpolation | `ecosystem/mora/scripts/run-mora.sh` contains `"${{PORT}/mora/"` | Script fails during shell expansion |
| Both preview launchers serve the wrong URL root | The Bash and PowerShell launchers serve `ecosystem/mora` as the HTTP document root but request `/mora/` | Requests resolve below an extra `mora/` path and do not address the tracked `index.html` |
| Browser smoke test has an undeclared dependency | `ecosystem/mora/tools/test_mora_browser.mjs` imports Playwright; root `package.json` declares no Playwright dependency or browser-test script | The test is not reproducible from the repository's declared Node dependencies |
| Mora CI points at legacy paths | `.github/workflows/mora.yml` checks `mora/app.js` and watches `mora/**`; current candidate UI sources are in `ecosystem/mora/` | The workflow does not validate the candidate UI tree and its syntax-check path is absent |

The root README, `docs/MORA_DESKTOP.md` and `docs/README.md` also link to `mora/index.html` and/or `prototype/mora-home.html`. Those paths are not present in the tracked DAK tree. The separately tracked `ecosystem/desktop-demo/mora-home.html` is a self-contained legacy demo, not the same path.

The root `CMakeLists.txt` refers to `mora/native/main.cpp` for the optional `dak_mora_native` target; that source path is also absent from the tracked tree. This is recorded as a separate build/ownership inconsistency, not silently repaired by a graphics-only change.

### 2. Visual-system consistency

The repository already has relevant visual guidance:

- `docs/INFERNAL_VISUAL_SYSTEM.md` establishes legibility-first hierarchy, project-owned palettes, semantic status cues, progressive glass, reduced motion and fallback behavior.
- `docs/visual-system.v1.json` defines a 4 px spacing base, 44 px minimum interactive targets, WCAG contrast targets and reduced-motion requirements.
- `docs/MORA_AMBER_DESIGN_SYSTEM.md` documents a warm Mora Amber palette, including `#D58B3D` as the main accent and `#EAA653` for hover/focus.
- `ecosystem/mora/styles.css` currently uses near-black surfaces and saturated `#FFD700` tokens.

This is a **design-source discrepancy**, not authorization to overwrite the active DAK brand colour. Before editing tokens globally, designate one versioned Mora desktop theme source and explicitly reconcile the Amber documentation with the current gold CSS and `DAK_ACCENT` source constant.

The candidate CSS also sets a 32 px base font size on `html, body`. This may be intentional in a prototype, but it materially affects every rem-based component size and must be checked at real browser viewports and OS text scaling before being retained.

### 3. Existing visual assets

| Path | Type | Bytes | Initial assessment |
|---|---:|---:|---|
| `assets/ivan-vhs-brand.svg` | SVG | 1,624 | Core brand mark; preserve pending identity review |
| `assets/readme/dak-overview.svg` | SVG | 4,958 | Architecture/overview illustration |
| `assets/readme/dak-visual-evolution-1993-2026.svg` | SVG | 4,757 | Desktop/mobile visual-history composition |
| `assets/readme/duckos-desktop.webp` | WebP | 10,880 | Existing desktop preview; visually inspected |
| `assets/readme/duckos-app-window.webp` | WebP | 10,616 | Existing app-window preview; visually inspected |
| `assets/readme/duckos-launcher.webp` | WebP | 6,702 | Existing launcher preview; visually inspected |
| `assets/readme/duckos-quick-settings.webp` | WebP | 5,766 | Existing quick-settings preview; visually inspected |
| `assets/readme/hero-banner-dark.svg` | SVG | 1,715 | Dark hero; 880×240 viewBox |
| `assets/readme/hero-banner-light.svg` | SVG | 1,715 | Light hero; matching 880×240 viewBox |
| `assets/readme/overview.svg` | SVG | 2,237 | Overview diagram |
| `assets/readme/pipeline.svg` | SVG | 2,800 | Pipeline diagram |
| `ecosystem/mora/icon.svg` | SVG | 473 | Mora icon; viewBox present, no title/desc |
| `mobile-dak/assets/dak-mark.svg` | SVG | 311 | Mobile mark; separate identity scope |
| `mobile/anthem-shell-concept.svg` | SVG | 6,784 | DAK ANTHEM mobile concept; keep separate |
| `projects/oplague/assets/motion-constitution-v2026.svg` | SVG | 7,951 | OPlague project asset |
| `projects/oplague/assets/oplague-workbench-preview.svg` | SVG | 3,758 | OPlague preview |
| `projects/oplague/assets/readme/dashboard.svg` | SVG | 5,752 | OPlague dashboard diagram |
| `projects/oplague/assets/readme/workflow.svg` | SVG | 4,770 | OPlague workflow diagram |
| `projects/oplague/assets/screenshots/oplague-workbench.png` | PNG | 39,447 | Federated project screenshot; not a Mora desktop capture |
| `projects/oplague/assets/visual-documentation-map.svg` | SVG | 4,377 | OPlague visual documentation map |
| `projects/pytyliki/assets/motion-constitution-v2026.svg` | SVG | 7,951 | Pytyliki project asset |
| `projects/pytyliki/assets/pytyliki-architecture.svg` | SVG | 3,867 | Pytyliki architecture |
| `projects/pytyliki/assets/pytyliki-hero.svg` | SVG | 2,976 | Pytyliki hero |
| `projects/pytyliki/assets/pytyliki-workstation-preview.svg` | SVG | 4,281 | Pytyliki workstation preview |
| `projects/pytyliki/assets/readme/dashboard.svg` | SVG | 5,731 | Pytyliki dashboard diagram |
| `projects/pytyliki/assets/readme/workflow.svg` | SVG | 4,789 | Pytyliki workflow diagram |
| `projects/pytyliki/assets/screenshots/pytyliki-workstation.png` | PNG | 51,506 | Federated project screenshot; not a Mora desktop capture |
| `projects/pytyliki/assets/visual-documentation-map.svg` | SVG | 4,215 | Pytyliki visual documentation map |
| `projects/reaper/assets/motion-constitution-v2026.svg` | SVG | 8,009 | Reaper project asset |
| `projects/reaper/assets/readme/dashboard-light.svg` | SVG | 5,726 | Reaper light dashboard |
| `projects/reaper/assets/readme/dashboard.svg` | SVG | 5,726 | Reaper dashboard |
| `projects/reaper/assets/readme/workflow-dark.svg` | SVG | 4,753 | Reaper dark workflow |
| `projects/reaper/assets/readme/workflow.svg` | SVG | 4,753 | Reaper workflow |
| `projects/reaper/assets/reaper-architecture.svg` | SVG | 3,185 | Reaper architecture |
| `projects/reaper/assets/reaper-hero.svg` | SVG | 2,434 | Reaper hero |
| `projects/reaper/assets/reaper-terminal-preview.svg` | SVG | 2,170 | Reaper terminal preview |
| `projects/reaper/assets/screenshots/reaper-studio.png` | PNG | 62,050 | Federated project screenshot; not a Mora desktop capture |
| `projects/reaper/assets/visual-documentation-map.svg` | SVG | 4,029 | Reaper visual documentation map |
| `projects/ventusample/assets/motion-constitution-v2026.svg` | SVG | 7,951 | VentuSample project asset |
| `projects/ventusample/assets/readme/dashboard.svg` | SVG | 5,737 | VentuSample dashboard diagram |
| `projects/ventusample/assets/readme/workflow.svg` | SVG | 4,766 | VentuSample workflow diagram |
| `projects/ventusample/assets/screenshots/ventusample-studio.png` | PNG | 97,296 | Federated project screenshot; not a Mora desktop capture |

**Screenshot status:** the repository root has no dedicated `assets/screenshots/` directory or root Mora capture pipeline. The four PNGs listed above belong to individual federated workbenches. They must not be presented as screenshots of the DAK desktop.

### 4. Visual inspection of the existing README previews

The four `assets/readme/duckos-*.webp` images were visually inspected. They show a dark desktop with restrained gold accents and related states (desktop, app window, launcher and quick settings). The previews are small (displayed at 800×500) and the UI labels are correspondingly difficult to read at README scale. The launcher and quick-settings compositions intentionally blur the background behind the foreground panel; this is visually coherent for modal emphasis, but still needs a higher-resolution capture to show text and controls clearly.

These images are useful as historical visual references. They are not accepted as new, freshly captured evidence for the current candidate Mora HTML runtime because the current application entry point cannot be executed from the documented repository setup.

### 5. SVG source checks

Nine core SVGs were checked directly: the root brand mark, four README diagrams/hero variants, Mora icon and DAK ANTHEM concept. All nine have a closing SVG element and a `viewBox`; none of the nine contains a script or a remote resource reference. Eight have `title` and `desc` metadata. The Mora icon is the exception and should receive accessible metadata if it is used as a standalone graphic.

This is a source-level check, not a full SVG render/visual inspection. The other 25 SVGs were inventoried but not parsed or visually reviewed in this pass.

## Capture plan after runtime repair

Use the actual repository UI, not a drawn substitute. Keep screenshot instrumentation separate from production behavior. Freeze only the capture environment (time, seed/data, animations); do not add demo values to the production UI.

| Capture ID | Viewport | Required real state |
|---|---:|---|
| `mora-desktop-overview` | 1440×900, DPR 2 | Workspace, status bar, app grid, widgets and dock visible |
| `mora-active-window` | 1440×900, DPR 2 | A real application window focused, other key regions still visible |
| `mora-window-maximized` | 1440×900, DPR 2 | Window expanded without overlapping system controls |
| `mora-controls` | 1440×900, DPR 2 | Actual settings and toggles in a non-default state |
| `mora-launcher` | 1440×900, DPR 2 | Launcher/search open with real registered entries |
| `mora-system-metrics` | 1440×900, DPR 2 | Only real or explicitly labelled demo metrics; unavailable values remain unavailable |
| `mora-files` | 1440×900, DPR 2 | File/workspace view with actual supported operations |
| `mora-notification` | 1440×900, DPR 2 | Toast after a real, reversible UI action |
| `mora-mobile` | 390×844, DPR 2 | Narrow layout, no horizontal overflow or clipped controls |

Do not create the metric or files scene unless those actual views are present in the selected UI. The matrix is a capture target, not a claim that every scene currently exists. Add light-theme captures only after the active theme contract is verified.

## Recommended implementation sequence

1. Decide and document the single canonical DAK/Mora desktop browser entry point and whether the screenshots target the browser shell, Qt host app, or both.
2. Repair the host route, serving root, preview launchers, missing UI dependencies and the app accent identifier with focused tests.
3. Reconcile Mora theme tokens against the active desktop visual identity. Preserve a project-owned palette; do not blanket-apply colours from the example brief.
4. Add a declared Playwright toolchain and deterministic capture-only mode. Keep fixtures, frozen clock and animation suppression out of production logic.
5. Capture the scenes above at desktop and mobile viewports; inspect every image for legibility, overflow, missing fonts/icons, empty states and overlay errors.
6. Add pixel/dimension/file-size checks, SVG linting, relative-link verification and screenshot captions.
7. Refresh README/docs only after the correct captures and paths exist. Retain the separate DAK ANTHEM mobile identity and individual federated project screenshots.

## Verification ledger

| Check | Result |
|---|---|
| Recursive Git tree inventory | **Passed** — 2,886 tracked tree entries; 42 visual assets enumerated |
| Four existing README WebP previews | **Visually inspected** — 800×500 previews; readability limits recorded |
| Nine core SVG source checks | **Passed** — viewBox/closing element present; no scripts or remote refs; one icon lacks title/desc |
| Broken links and path mappings | **Confirmed blockers** — see runtime table above |
| Browser launch / real UI state capture | **Not run** — entry point and module graph are unresolved |
| Playwright smoke test | **Not run** — dependency is undeclared and runtime cannot currently be served |
| Native Qt desktop rendering | **Not run** — no native GUI session or build environment was available for this remote repository audit |
| Pixel-level contrast / layout / DPI assessment | **Not run** — requires a running UI and real rendered frames |
| Binary PNG/WebP metadata beyond the four inspected WebP previews | **Not fully checked** — remaining images were inventoried by tracked path and byte size only |

No image was deleted or rewritten. No application source, theme token or screenshot was changed in this audit-only pass.

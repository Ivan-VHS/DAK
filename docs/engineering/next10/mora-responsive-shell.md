# NEXT-10 — MORA responsive native shell

**Task:** Bring the real Qt host shell closer to the product concept without changing its launcher, catalog, capability or kernel boundaries.  
**Owner:** `Ivan-VHS/DAK`  
**Branch:** `feat/mora-responsive-native-shell`  
**Primary workstream:** Domain & Integration Engineering

| # | Outcome | Evidence / acceptance gate | Risk and contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect the native shell, Continuum layout policy, build graph and DAK safety rules. | Source paths and ownership boundaries recorded; no kernel/host confusion. | Some hidden task/workstream metadata paths are unavailable through the connector. | High | Verified |
| 2 | Define a bounded C contract for adaptive grid columns under the existing platform column ceiling. | Pure helper; rejects invalid arguments; no ABI struct layout change. | Keep arithmetic widened and avoid layout mutation. | High | In progress |
| 3 | Implement C helper and regression cases for 1–4 columns, policy caps and invalid widths. | `dak-continuum-state` test passes in CI. | Local build environment is not attached to this session; rely on repository CI for compilation evidence. | High | Ready |
| 4 | Connect Qt viewport sizing to the C policy helper, retaining logical-pixel sizing and DPI-aware host behavior. | Resizing the actual viewport changes column count without losing app selection or catalog state. | Qt resize events can occur before layout settles; defer one event-loop turn. | High | Ready |
| 5 | Refine the real card hierarchy, interactive targets, focus state, empty state and dock labels. | Cards stay readable; keyboard focus is visible; search/category no-results state is explicit. | Do not recolor domain status or misreport launch maturity. | High | Ready |
| 6 | Run native continuum tests, desktop catalog tests and desktop smoke test on supported Qt hosts. | CTest pass with exact target and runner. | Qt is optional in some build agents; skipped targets remain unverified. | Medium | Predicted |
| 7 | Run visible-window qualification at Windows Per-Monitor-V2 scaling (100%, 150%, 200%). | Real HWND, WM_NULL response and PMv2 evidence. | Requires Windows runner; offscreen Qt cannot substitute. | Medium | Predicted |
| 8 | Capture real MORA screenshots at common desktop widths and compare density, alignment and clipping. | Screenshots from the built app, not a static mock. | No Windows desktop capture service is available in this session. | Medium | Predicted |
| 9 | Apply the same concept-to-runtime audit to Pytyliki, Reaper Studio, OPlague, VentuSample, MEMENTO and Ynifed using each product's existing toolkit. | Per-product contracts, tests and truthful maturity labels; no forced toolkit migration. | Some products have a spec but no verified runnable native presentation. | Medium | Predicted |
| 10 | Update the shared visual atlas and close each product's real screenshot / accessibility / DPI acceptance gates. | Versioned visual atlas with source revisions and evidence links. | Do not publish concept imagery as proof of running UI. | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** DAK's native MORA host uses Qt 6 Widgets; its existing Continuum contract provides a form-factor column ceiling. The native shell is not the kernel compositor.
- **Known:** Qt widget dimensions are logical dimensions under the host's high-DPI model; the C helper consumes logical width and leaves the policy ceiling authoritative.
- **Inferred:** A minimum card width of 248 logical dp and a 16 dp inter-card gap will preserve legibility on the existing content density. These are tunable presentation constants, not hardware facts.
- **Unknown:** The exact appearance on the target Windows fonts, display scaling and multi-monitor layout until a real Windows window is captured and qualified.
- **Unknown:** CI build/test result for this branch until the PR workflow runs.

## Delivery boundary

This change improves the native host presentation only. It does not implement a DAK kernel compositor, alter driver/device permissions, make unported applications launchable, or change any domain service.

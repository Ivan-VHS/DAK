# NEXT-10 — OPlague Imperial Blue / Glass adaptation

**Scope:** apply the user-selected five-color OPlague palette and the useful, performance-safe parts of Imperial Noir & Glass.  
**Primary workstream:** Domain & Integration Engineering (OPlague).  
**Baseline:** main, 2026-12-19.  
**Known:** Tk is the primary launcher; it retains a Windows-only top-level Mica request and opaque fallback. The compiled Slint source is apps/desktop/ui/app.slint. The product site is site/index.html and the main navigator is control-center/. Mora uses mora/theme.json.  
**Inferred:** the five-color product palette should be consistent across all active OPlague-owned UI surfaces and not propagate to other repositories.  
**Unknown:** actual Windows Mica appearance, 200% scaling, assistive-technology behavior and cross-platform visual equivalence have not been requalified in this task.

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Reconcile repository instructions, actual UI entry points and current design work | Read architecture, theme, build source, tests, UI entry points and existing visual changes | Parallel design branches may be stale; work from current main | High | Verified |
| 2 | Define palette roles, contrast rules and bounded material hierarchy | Product-local spec records all five exact values and safe text/boundary pairs | Red/Cerulean cannot be general text colors; reserve for non-text signals | High | Verified |
| 3 | Adapt Tk semantic tokens without breaking saved settings | Five exact palette tokens mapped; \`dak\` key and legacy aliases retained; Mica remains platform-gated | Keep the existing settings store and opaque fallback | High | Applied |
| 4 | Add regression tests for palette roles, material fallback and status semantics | Theme regression tests cover tokens, contrast, semantic signals and Mica fallback | The dedicated OPlague unit-test job passed on earlier branch commit \`933658a7\`; final PR revision remains under CI | High | Implemented / CI pending |
| 5 | Adapt the actually compiled Slint desktop UI | Update \`apps/desktop/ui/app.slint\`; keep data panels opaque and preserve actions | Root \`ui/app.slint\` is a legacy duplicate and remains untouched | High | Applied / native build pending |
| 6 | Apply progressive glass to active web surfaces | Product site and Control Center use the same semantic CSS palette, shell blur, solid fallback, focus and reduced-motion rules | Blur is decorative enhancement only; dense text and inventory remain opaque | High | Applied |
| 7 | Align the product identity and Mora integration | README hero, application catalogue, Mora JSON theme, Control Center docs and Mora theme docs are consistent | Shared IVHS Triad 22 and unrelated repository assets remain unchanged | High | Applied |
| 8 | Run Python and Rust validation | Python discovery, Cargo fmt/tests/Clippy and Slint build on the final PR head | Report actual CI outcomes; do not infer success from queued checks | Medium | CI in progress |
| 9 | Review accessibility and platform boundaries | Keyboard focus, status labels, reduced motion, 100–200% scaling, Mica and multi-monitor behavior | Windows and assistive-technology review require target-machine evidence | Medium | Manual qualification pending |
| 10 | Seal a reviewable PR and refresh this horizon | Draft PR contains a focused diff, explicit evidence and remaining qualification gaps | Keep PR unmerged until final checks and review complete | High | Draft PR #516 open |

## Change rationale

This is a product-local adaptation, not a wholesale adoption of the uploaded monochrome/yellow palette. The five OPlague colors remain authoritative for OPlague. Glass is confined to shell chrome and real transient surfaces where it can be progressively enhanced. Dense inventory, package inspection, diagnostic and evidence views stay opaque. No driver, device, package, inventory or evidence behavior is in scope.

# Mora calm desktop 2026 — NEXT-10 forecast

**Task:** `mora-calm-desktop-2026`  
**Repository:** `Ivan-VHS/DAK`  
**Outcome:** turn the existing Qt 6 Mora host into a calm, responsive desktop workspace with four explicit workspaces, focus mode, adaptive composition and a tested native layout contract. Keep the single black/white/gold DAK palette, native application catalog and existing process/capability boundaries.

## Known / Inferred / Unknown

- **Known:** `desktop-native` is the host-native Qt 6 desktop target; its catalog and fixed-target launcher already exist. The UI currently presents a searchable application grid, a small dock and Continuum status.
- **Known:** `foundation/mora_theme_contract.c` already validates contrast and 44 px target size. The existing Reaper adaptive-layout contract and shell documentation establish a content-first, reduced-motion, high-DPI direction.
- **Inferred:** the calm-screen request is a refinement of the existing DAK/Mora visual language, not a new palette or separate shell.
- **Unknown:** no local target hardware or current Qt build environment has been established in this work session. CI and/or a reproducible native build must provide compilation evidence.
- **Unknown:** the kernel-owned compositor is not the same artifact as the Qt host adapter. This task must not claim kernel-level window management or GPU acceleration.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect repository, ownership, current Qt shell, design and test contracts | `AGENTS.md`, NEXT-10, tree, native sources and test targets inspected | Large repository; keep scope on the canonical Qt host | High | Verified |
| 2 | Add a bounded C11 layout profile resolver | C11 implementation and regression cases authored; locally exercised with strict compiler flags | Full repository CTest target remains unrun | High | In progress |
| 3 | Integrate the layout contract into the native desktop target | CMake links resolver and adds the focused CTest executable; Qt configure/build not available locally | Qt 6 SDK absent in this environment | High | In progress |
| 4 | Implement Home, Studio, Play and System workspaces | Qt host now filters the existing catalogue by bounded workspace IDs; still needs Qt compile/smoke validation | Category mapping may need refinement against the full catalog | Medium | In progress |
| 5 | Add focus mode and a contextual side rail | Focus toggle, keyboard exit, and catalog-derived context summary are wired in Qt host | Needs UI smoke validation at compact width | High | In progress |
| 6 | Apply responsive reflow and keyboard navigation | C profile consumed by resize handler; workspace shortcuts and scroll-safe 44 px Dock targets added | High-DPI and accessibility settings still need end-to-end verification | Medium | In progress |
| 7 | Add a Reaper policy contract and conformance tests | Reaper returns the same bounded workspace/layout decisions as the native C contract | Runtime availability uncertain; preserve policy as executable source and record test limitation | Medium | Predicted |
| 8 | Document behavior, boundaries and the exact DAK integration path | `docs/MORA_CALM_DESKTOP_2026.md` added with host/kernel boundary and verification commands | Keep release claims tied to tested target | High | Verified |
| 9 | Run focused native C tests and CI build/test workflows | Local strict C11 profile harness passed; PR #513 triggered 33 GitHub Actions runs, including native desktop and Reaper contract checks; last observed state was queued | Qt 6 SDK absent locally; CI conclusions still pending | Medium | In progress |
| 10 | Review branch diff and open a PR | PR #513 opened from `feat/mora-calm-desktop-2026` to `main`; the PR follows the current branch head automatically | Do not merge before required CI/review | High | Verified |

## Execution update

The C11 profile behavior passed a local strict-warning compile/run using a local materialization of the committed resolver and the specified profile cases. The full repository CMake/Qt target was not built because Qt 6 development packages are unavailable in the current execution environment. The Reaper conformance source was added but its language runtime was not executed. PR #513 is open; at the last workflow poll for the latest checked head, the repository's native desktop, Reaper, language and quality checks were queued with no conclusions yet.

## Implementation decisions

- Primary policy language: **Reaper**, because the shell's portable layout decisions are DAK-owned policy.
- Native layout mechanism: **C11**, a small deterministic resolver consumed by the Qt 6 host.
- Existing host adapter: **C++20**, limited to UI construction and wiring; no new third-language product runtime.
- Preserve current application registry, allowlisted process launcher, Continuum snapshots and capability boundaries.
- Keep the single DAK noir palette and use translucency only as progressive enhancement with a solid fallback.
- Keep workspace switching local and reversible. It does not grant permissions or change process privileges.
- Treat reduced motion, visible keyboard focus, readable status labels and target sizing as acceptance criteria.

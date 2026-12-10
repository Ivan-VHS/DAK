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
| 2 | Add a bounded C11 layout profile resolver | Validate 320–16384 px dimensions, scale range, null output and deterministic breakpoints with focused C tests | Invalid or undersized display metrics; reject rather than guess | High | Ready |
| 3 | Integrate the layout contract into the native desktop target | CMake links the resolver into the Qt host and runs its C regression target | Cross-platform compiler differences; keep API C11 and integer-only | High | Predicted |
| 4 | Implement Home, Studio, Play and System workspaces | Existing catalogue entries are filtered by deterministic category/ID rules; no catalogue duplication | Categories may be broad; retain an All/Home view | Medium | Predicted |
| 5 | Add focus mode and a contextual side rail | Focus hides nonessential chrome; context counts derive from catalog state | Do not hide primary navigation or Escape path | High | Predicted |
| 6 | Apply responsive reflow and keyboard navigation | Compact/medium/wide profiles change columns, side rail and dock behavior; Alt+1..4 and Ctrl+Shift+F work | Display scale can over-compress; cap density and retain 44 px targets | Medium | Predicted |
| 7 | Add a Reaper policy contract and conformance tests | Reaper returns the same bounded workspace/layout decisions as the native C contract | Runtime availability uncertain; preserve policy as executable source and record test limitation | Medium | Predicted |
| 8 | Document behavior, boundaries and the exact DAK integration path | New Mora calm-desktop guide distinguishes host-native from kernel-owned behavior | Avoid overstating compositor, cloud or hardware capabilities | High | Predicted |
| 9 | Run focused native C tests and CI build/test workflows | CTest and existing native Mora CI report actual results | Qt SDK/CI runner limitations; report unrun checks explicitly | Medium | Predicted |
| 10 | Review branch diff and open a PR | Changed paths, test evidence, rollback and remaining gaps reviewed | No direct main-branch mutation or unverified merge | High | Predicted |

## Implementation decisions

- Primary policy language: **Reaper**, because the shell's portable layout decisions are DAK-owned policy.
- Native layout mechanism: **C11**, a small deterministic resolver consumed by the Qt 6 host.
- Existing host adapter: **C++20**, limited to UI construction and wiring; no new third-language product runtime.
- Preserve current application registry, allowlisted process launcher, Continuum snapshots and capability boundaries.
- Keep the single DAK noir palette and use translucency only as progressive enhancement with a solid fallback.
- Keep workspace switching local and reversible. It does not grant permissions or change process privileges.
- Treat reduced motion, visible keyboard focus, readable status labels and target sizing as acceptance criteria.

# Internal Frontend Migration v1

**Repository:** OPlague  
**Application/view semantics:** Reaper (.rpr)  
**Native host and renderer owner:** Pytyliki  
**OPLAG role:** static platform/surface inventory, not a UI language  
**Status:** static inventory compiler support and source registry implemented; Reaper UI IR and Pytyliki renderer are not implemented; a dedicated PR-diff gate now blocks new foreign frontend sources and premature legacy deletion.

## Ownership

OPlague has distinct source languages with distinct jobs. OPL (`.opl`) remains the bounded read-only inspection workflow language. OPLAG (`.oplag`) remains the declarative platform-manifest language. Neither grammar is silently merged with the other or repurposed as a general-purpose screen language.

Reaper is the canonical source for application logic, view structure, state, events, navigation, accessibility intent and user-facing workflow policy. Pytyliki owns bounded native host mechanisms and the future native renderer. OPlague owns domain evidence and read-only inspection semantics.

## Audited frontend surfaces

The authoritative path inventory is `.vhs/frontend-migration.v1.json`. It includes both Slint source paths (the crate build input and the root-level alternate), the Python/Tk workbench and its host helpers, the separate budget window, the Slint Cargo dependency manifest, and shared CSS token files. The OPLAG compiler also accepts static `surface` declarations; see `examples/frontend-migration.oplag`.

| Surface | Current source/runtime | Target owner | Current state |
|---|---|---|---|
| Control Center | HTML + JavaScript + CSS, browser DOM | Reaper | Legacy compatibility |
| Desktop view | Slint | Reaper | Legacy compatibility |
| Desktop event/host glue and build manifest | Rust + Slint host + Cargo dependency manifest | Pytyliki native host; Reaper owns view semantics | Legacy compatibility |
| Python workbench and theme/motion helpers | Python + Tkinter | Reaper view semantics; Pytyliki host mechanisms | Legacy compatibility |
| Shared visual tokens | CSS custom properties | Reaper UI token contract | Legacy compatibility |

The OPLAG `surface` declaration records source path, source language, renderer, owner and maturity. It is metadata only: it never compiles, loads, evaluates or translates those frontend files. Its `--root` verification checks that each declared path is a regular, non-symlink file under the selected project root.

## Target contract

`ivhs-ui-ir-v1` is the planned internal surface representation. It must preserve component identity, layout, state transitions, events, navigation, keyboard handling, accessibility roles/names/focus, design tokens, resource limits, host effects and source-map provenance. Unsupported nodes must fail closed.

The target host is Pytyliki native rendering, not Slint, Tkinter or a browser framework. Generated host artifacts may be used during bootstrap only when they are reproducible from internal source and are not treated as hand-authored source of truth.

## Migration order

1. Inventory and track every current frontend source and host adapter; keep compatibility paths until verified replacements exist.
2. Specify Reaper UI declarations and typed `ivhs-ui-ir-v1`.
3. Implement syntax, typed validation, source maps and conformance fixtures in Reaper.
4. Implement deterministic host lowering and the Pytyliki native event/render loop.
5. Port the Control Center and desktop interactions; preserve read-only device/driver boundaries.
6. Port accessibility, keyboard navigation, reduced motion, responsive behavior and error states.
7. Compare legacy and internal surfaces with differential interaction tests on supported targets.
8. Switch each surface independently behind a reversible selector.
9. Retire Slint, Tkinter and browser-authored sources only after target builds, parity, security and rollback evidence pass.

## Safety and compatibility

OPLAG remains static and deny-by-default. A frontend inventory never changes OPlague's read-only inspection policy. UI migration must not add driver installation, driver loading, device mutation, firmware writes, package payload execution, DLL loading or network effects.

No current frontend file is deleted in this increment. The manifest status is `legacy_compatibility` until the corresponding Reaper UI IR and Pytyliki rendering path are executable and verified. `.github/workflows/internal-ui-source-gate.yml` checks PR diffs against the base inventory and blocks unregistered new frontend files or legacy deletions without all eleven evidence items. Repository branch protection must require this workflow as a status check.

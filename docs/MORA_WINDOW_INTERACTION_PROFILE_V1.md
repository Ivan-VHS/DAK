# Mora Window Interaction Profile v1

**Owner:** Ivan-VHS / DAK  
**Status:** schema and per-project profiles specified; native consumption not yet verified  
**Reference:** user-supplied SDL2 desktop-window prototype (2026-12-07)

## Purpose

The supplied C/SDL2 sample contributes a compact interaction vocabulary: multiple surfaces, a visible active window, pointer focus, title-bar dragging, close controls, top-level shortcuts, a bottom dock and restrained translucent panels. It is a reference for adapting each application's window and panel behavior—not a shell to copy into every repository.

The original sample is not production-ready: `update_logic` is declared but not defined, labels are placeholder rectangles, initialization and renderer failure paths are incomplete, window ordering is not a complete z-order model, and closing by swapping array entries can invalidate the focused index. No repository should claim to ship this exact SDL2 loop.

## Ownership and implementation rule

- DAK owns Mora's desktop composition, workspace/window lifecycle, app rail, Orbit context rail, dock, focus routing and native process/session boundary.
- A project owns its task-specific application surface and domain data. An app profile must not implement a second desktop, duplicate the global dock, or grant itself OS capabilities.
- Native host frameworks own native top-level window chrome, OS focus and platform window movement. Panel-only workbenches remain embedded in Mora and do not invent detached windows.
- Profiles are declarative integration metadata. `status: specified` and `verification_status: not_run` must remain unchanged until a renderer consumes the profile and the required UI, accessibility and regression checks pass.

## Mapping from the SDL2 reference

| Reference behavior | Mora / repository adaptation |
|---|---|
| `Window[]`, focus index and close button | DAK window/session policy plus host-owned application lifecycle; stable application/window identity is required |
| Header drag and mouse offset | Native title-bar movement for registered applications; Mora shell-managed drag only for shell-owned surfaces |
| Click-to-focus and reverse-order hit testing | Native activation for top-level windows; explicit panel focus within embedded workbenches |
| Three top controls | Mora top system bar and labeled Orbit rail; controls must have text/accessible names, not placeholder icons |
| Bottom three-item dock | Global Mora dock with pinned, active and minimized groups; project actions stay in the app surface |
| Glass panels and beige/red palette | Existing `MORA_THEME_MODE` tokens remain authoritative; warm linen, espresso and restrained clay/red references are adapted as semantic accents, not hard-coded replacements |
| Fixed 1280×720 geometry | Responsive work-area constraints; layouts reflow and never cover essential controls |

## Interaction invariants

1. Focus and z-order use stable identities; closing or hiding one surface cannot silently transfer focus to an unrelated index.
2. Dragging is limited to an explicit title bar and constrained to the current work area. Embedded panels are rearranged only through the host's panel model.
3. Close, minimize and restore follow the owning application's lifecycle. Hiding a panel must preserve its context; destructive domain changes remain separate, explicit actions.
4. All visible controls have keyboard access, visible focus, accessible names and a target size of at least 44 px where touch is supported.
5. Reduced-motion preferences are honored. No animation or glass effect may obscure text, formulas, waveforms, diagnostics or evidence.
6. No hidden polling, automatic command execution, privileged operations or remote theme fetches are introduced by a presentation profile.

## Project profiles

- [DAK shell profile](../mora/window-profile.v1.json)
- [Pytyliki profile](https://github.com/Ivan-VHS/Pytyliki/blob/main/integrations/mora/window-profile.v1.json)
- [Reaper profile](https://github.com/Ivan-VHS/Reaper/blob/main/integrations/mora/window-profile.v1.json)
- [OPlague profile](https://github.com/Ivan-VHS/OPlague/blob/main/integrations/mora/window-profile.v1.json)
- [VentuSample profile](https://github.com/Ivan-VHS/VentuSample/blob/main/integrations/mora/window-profile.v1.json)
- [Kaskad profile](https://github.com/Ivan-VHS/Kaskad/blob/main/integrations/mora/window-profile.v1.json)
- [Ynifed profile](https://github.com/Ivan-VHS/Ynifed/blob/main/integrations/mora/window-profile.v1.json)
- [MEMENTO profile](https://github.com/Ivan-VHS/MEMENTO/blob/main/integrations/mora/window-profile.v1.json)

The machine-readable contract is [`mora-window-profile.v1.schema.json`](../schemas/mora-window-profile.v1.schema.json). Each profile is a project-specific view definition; it is not evidence of a running native launcher or a fully implemented Mora panel.

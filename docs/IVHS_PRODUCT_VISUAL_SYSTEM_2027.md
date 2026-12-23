# IVHS Product Visual System 2027

## Purpose

One visual contract for every working product surface across the Ivan-VHS portfolio. The system standardizes shell geometry, typography, spacing, controls, navigation, window chrome, focus and state presentation. It does **not** erase a product's domain identity or imply that an unfinished feature exists.

## Core visual language

| Role | Token | Value |
|---|---|---|
| Canvas | Obsidian | `#050505` |
| Main surface | Carbon | `#101010` |
| Raised surface | Graphite | `#181818` |
| Active surface | Slate black | `#232323` |
| Primary text | Chalk | `#F7F7F5` |
| Secondary text | Ash | `#D7D7D2` |
| Muted text | Smoke | `#A2A29C` |
| Divider | Iron | `#343434` |
| Strong divider | Steel | `#515151` |
| Primary accent | Signal yellow | `#FFE600` |
| Focus | Soft signal | `#FFF29A` |

Use a 4 px spacing base (4 / 8 / 12 / 16 / 24 / 32 / 48), 9 px control corners, 13 px cards and 16 px windows. Body copy uses a locally available UI sans; source paths, IDs, numbers and diagnostics use a local monospace. Never fetch fonts or other UI assets from a CDN at runtime.

## Rules for every working screen

1. **One shell, one hierarchy.** Keep product identity and page title in a persistent header; keep primary navigation in a stable rail or compact tab row; keep one obvious primary action per work area.
2. **Panels are information surfaces, not decoration.** Use restrained graphite cards, thin borders, and clear grouping. Avoid stacked glass, glow, oversized empty cards and excessive gradients.
3. **Catalogues are scannable.** Search and filters stay at the top; rows/cards align to a common grid; state, category and action remain separate fields; selected and hover states are explicit.
4. **Settings are organized by task.** Group appearance, accessibility, workspace, integrations and advanced controls. Show the current value and the effect of every preference. Destructive/reset actions stay visually separate.
5. **Dialogs and auxiliary windows inherit the parent theme.** Apply the same tokens to command palettes, file/report previews, context menus, inspectors, About windows and custom confirmations. Do not rely on platform-default colors for custom surfaces.
6. **Status is never colour-only.** Pair colour with a label or icon for ready, running, warning, failed, unavailable, planned and unsupported states.
7. **Input is keyboard- and touch-ready.** Target at least 44 px for primary hit areas, use visible focus rings, retain shortcuts, and ensure every action has a disabled and busy state.
8. **Motion is functional.** Short transitions communicate selection and panel changes; honour `prefers-reduced-motion`; do not animate telemetry or imply activity that is not observed.
9. **Responsive layouts preserve priority.** Collapse side rails before hiding labels; keep the primary action and title visible; stack inspectors below their list when width is limited.
10. **Keep domain-specific data honest.** Unknown values remain unavailable, partial features are labelled as partial, and previews are distinguished from native or privileged execution.

## Product adapters and surface inventory

| Product | Real interface surfaces | Visual treatment |
|---|---|---|
| Duck / MORA | Browser shell, native Qt shell, launcher/catalogue, workspaces, file workbench, quick settings, notifications, command palette, dock and mobile shell | Canonical black / white / signal-yellow shell |
| Pytyliki | One native Workbench with Overview, Processor, Measurements, Reports, Console, Capabilities and Settings; native file/control-center dialogs | Dense engineering layout, mono data, yellow action/focus |
| Reaper | Studio IDE, project explorer, editor, diagnostics, debugger, run output, command palette, UI/UX Builder, VHS-66 catalogue and auxiliary tools | Code-first dark workbench, yellow active/focus, semantic status labels |
| OPlague | Slint native Workbench and Python inspection compatibility window; overview, topology, packages, diagnostics, profiles and journal | Evidence-first inspection surfaces, strict separation between read-only review and approved changes |
| VentuSample | Qt audio workstation, generator, DAW/mixer, production tools, sample/catalogue dialogs, script and analysis windows | Audio-first dense work surface; yellow transport/selection, distinct track and meter data |
| Kaskad | Research-site surfaces and mathematical/catalogue pages | Shared frame and controls; notation and evidence remain dominant |
| Kungen | Learning handbook, lesson/catalogue and practice pages | Shared navigation and reading measure; instructional illustrations retain their own identity |
| SAM | CLI / GitHub automation control plane; no native graphical workbench identified in the inspected repository | Do not invent a GUI. Keep terminal output and reports aligned with the same semantic status vocabulary |

## Implementation boundaries

- Duck browser desktop styles are presentation-only and do not change app routing, process launch, local storage, or claimed kernel capabilities.
- Duck native Qt and browser surfaces are separate adapters that share tokens; the Qt host remains a host application.
- Pytyliki keeps the seven existing in-window work areas and its read-only processor/measurement contracts.
- Reaper theme changes do not change language/runtime behavior or enable unavailable capabilities.
- OPlague inspection remains non-mutating by default; visual affordances must not make a privileged change appear to be a normal browsing action.
- VentuSample keeps audio callbacks free of presentation work. Theme and layout changes stay on the GUI thread.

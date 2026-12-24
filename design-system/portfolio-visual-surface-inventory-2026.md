# IVHS Portfolio Visual Surface Inventory — 2026

## Purpose

This inventory defines one shared interaction standard for the connected Ivan-VHS application portfolio while preserving the individual visual identity and information density of each product.

The shared standard is not a single skin. It is a common visual grammar:
- A 4 px spacing base with a practical 8 / 12 / 16 / 24 / 32 px rhythm.
- Clear page, surface, elevated-surface, border, text, muted-text and semantic-status roles.
- Keyboard-visible focus, visible disabled states and state labels that do not rely on colour alone.
- Motion that respects reduced-motion preferences.
- Responsive layouts and comfortable pointer/touch targets.
- Consistent dialog, toolbar, navigation, table, input and empty-state behaviour.
- No fabricated system telemetry and no visual presentation of unsupported host capabilities.

## Product identities and verified UI surfaces

### Duck / MORA — `Ivan-VHS/DAK`

**Identity:** Imperial Noir / MORA. Near-black canvas, graphite surfaces, white typography and signal-yellow actions.

**Verified surfaces:** browser desktop shell, MORA desktop stage, top bar, navigation rail, workspace panels, application catalogue, launcher, dock, workspace switcher, wallpaper selector, tray, notifications, command palette, file manager, inspector, dialogs and settings surfaces. Mobile companion has home, application library, content panels, settings cards and bottom navigation. Native Qt desktop has a separate desktop window, catalogue, dock, app cards, quick settings and native app dialogs.

**Implementation:** the browser and mobile shells receive a final presentation layer in this branch. The native Qt shell already has its own dark / white / yellow Qt stylesheet and is not changed by the browser CSS.

### Reaper — `Ivan-VHS/Reaper`

**Identity:** Reaper Studio editor-first engineering interface. The `mora` preset supplies the monochrome / yellow dark theme; light, dark, dawn, sunset and night presets remain available.

**Verified surfaces:** main editor window, toolbars, project tree, editor, notebook tabs, tables, entries, command workflows and separately opened Studio tools. The theme engine applies semantic palette roles to ttk and classic Tk widgets.

**Implementation:** existing native theme engine is retained. Reaper's editor semantics and source-code contrast take priority over decorative uniformity.

### Pytyliki — `Ivan-VHS/Pytyliki`

**Identity:** Imperial Noir Workbench. Obsidian Ink, graphite, chalk-white and Solar Punch yellow.

**Verified surfaces:** one main Workbench window with seven in-window areas — Overview, Processor, Measurements, Reports, Console, Capabilities and Settings — plus native open/save dialogs, repeat configuration and About.

**Implementation:** this branch aligns the actual Tk palette with the existing Imperial Noir specification and extends the common ttk theme to tabs, tables, inputs, selectors, spinboxes, check/radio controls, progress, scales and scrollbars. The single-window model and all existing command behaviour remain unchanged.

### OPlague — `Ivan-VHS/OPlague`

**Identity:** MORA Light / Dark device-inspection workbench. The dark profile uses near-black, white, graphite and yellow; the light profile remains available.

**Verified surfaces:** device inventory, package inspection, device/driver management, filtering, tables, report/log surfaces, motion settings, project-quality panel and native file/package dialogs.

**Implementation:** existing semantic theme engine remains the source of truth. The visible operating-system label in the workbench header is corrected to **Duck**; repository and internal identifiers remain unchanged.

### VentuSample — `Ivan-VHS/VentuSample`

**Identity:** music-production instrument and sample workstation. MORA dark / Imperial palettes coexist with Lobster Noir's sleeve-cream, burgundy, amber, cut-pink and meter-teal identity.

**Verified surfaces:** main generator workspace, theme selector, audio-script dialog, quantum audio lab, CineForge, stochastic tools, audio suite, control-center catalogue and the DAW studio when the Qt Multimedia build dependency is available.

**Implementation:** the existing Qt material palette is applied to material surfaces and dialogs. Product-specific audio controls remain distinct from general operating-system panels.

### Kaskad — `Ivan-VHS/Kaskad`

**Identity:** editorial mathematical/research interface. Jade, mineral green, parchment, restrained violet and warm gold remain the product's own identity.

**Verified surfaces:** responsive site shell, navigation, editorial sections, formula/specimen layouts, examples, catalogue and content cards, tables, links and call-to-action surfaces.

**Implementation:** the existing layered site stylesheet remains in place. Kaskad is a content-led web product, not a desktop window manager; it should not receive fake OS window chrome.

### SAM — `Ivan-VHS/SAM`

**Identity:** technical control-centre catalogue. Dark graphite, precise type hierarchy, yellow emphasis and status-led presentation.

**Verified surfaces:** repository-local control-centre header, overview metrics, main application summary, grouped component catalogue, search/filter controls, source links and status labels.

**Implementation:** the existing dedicated CSS and catalog renderer remain the presentation contract. SAM is a catalogue/control-centre surface, not a general desktop shell.

### KUNGEN — `Ivan-VHS/Kungen`

**Identity:** Quiet Prism editorial learning system. Violet, porcelain, haze-grey and prism-lilac/blue/sea-glass accents.

**Verified surfaces:** documentation navigation, page typography, tables, code, admonitions, buttons, diagrams/specimen blocks, mobile content layout, dark/light schemes and print presentation.

**Implementation:** retain the established KUNGEN palette and editorial visual rhythm. Do not recolour the learning system with MORA yellow.

## Change set in this branch family

| Repository | Pull request | Scope |
|---|---:|---|
| DAK | #835 | Browser desktop and mobile shell final visual layer |
| Pytyliki | #745 | Imperial Noir palette and complete ttk control family |
| OPlague | #609 | Canonical Duck OS label in the application header |

## Review status and boundaries

- The inventory is based on connected repository source and stylesheet inspection, not on a claim that every screen has passed screenshot review.
- GitHub Actions for the three draft pull requests are queued; no passing CI result is claimed here.
- Native Duck Qt, Reaper, OPlague, VentuSample, Kaskad, SAM and KUNGEN retain their own implementation stacks and visual identities; browser CSS is never treated as proof that native windows were updated.
- MEMENTO, Ynifed and any other repositories not present in the connected GitHub repository list are outside this code change set.
- Final acceptance requires reviewing rendered states at desktop and compact viewport sizes, plus native dialogs and settings windows on their supported platforms.

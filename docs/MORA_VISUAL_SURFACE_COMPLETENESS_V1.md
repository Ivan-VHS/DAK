# Mora — complete visual surface standard v1

**Scope:** desktop shell, application catalogue, application detail windows, built-in system-app overlays, settings and file workbench.

## Connected surfaces

The desktop entry point loads the existing UI layers for the catalogue and system applications, plus their dedicated layout styles. The final override establishes one visual vocabulary without replacing existing behavior.

- Desktop workspace, persistent navigation, product shortcuts, task dock and responsive 16:9 frame.
- App catalogue: category filters, search, result count, application/service/workbench cards, empty state and compact layouts.
- Detail windows: route lists, state labels and capability notices.
- Window switcher and minimized-window strip.
- Quick-settings tray, local preview toggles, workspace selector, snap preview and accessibility control.
- Command/search palette and session notifications.
- File workbench: menus, explicit folder picker, list/grid presentation, search, file inspector, empty state and read-only footer.
- Built-in panels: DAK Store, Reaper Terminal, Workspaces, Control Center, Expedition, Mora Monitor, Kavun, VHS Visual Studio, Cloud and SetupUP settings.
- Settings rows, scale, reduced motion, high contrast, tables, terminal output, state notices and action controls.

## Visual grammar

- Structural palette: black, white and graphite; yellow is reserved for selection, focus and primary actions.
- Product personality comes from composition, domain typography and glyphs rather than a rainbow of unrelated interface colors.
- Spacing rhythm: 4 / 8 / 12 / 16 / 24 / 32 px.
- Window radius: 22 px; card radius: 14–16 px; control radius: 9–11 px.
- Keyboard focus remains visible. Reduced-motion preferences suppress nonessential animation.
- The light profile inverts neutral surfaces while keeping the same limited color vocabulary.

## Capability boundary

An app-catalogue card does not prove that a native executable, device driver or privileged service is connected. Preview and host-handoff states stay explicitly labelled. Empty, pending, denied and unavailable states must be understandable; demonstration values must not be presented as live host telemetry.

## Acceptance checklist

- [ ] Catalogue filters, search and empty results work by keyboard.
- [ ] Detail windows, route lists, window switcher and minimized strip remain operable.
- [ ] Quick settings and workspace controls preserve their existing state transitions.
- [ ] File manager retains the explicit folder-picker and read-only behavior.
- [ ] Built-in app panels retain focus management, Escape close and preference storage.
- [ ] Settings controls preserve validation and persistence.
- [ ] Desktop, narrow-window and reduced-motion layouts remain legible.
- [ ] No preview route is relabelled as a native app launch or privileged operation.

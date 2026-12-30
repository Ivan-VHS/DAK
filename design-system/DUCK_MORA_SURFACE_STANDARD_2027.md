# Duck / Mora — visual surface standard 2027

**Scope:** the browser-native Duck desktop shell and its app windows, catalogues, settings, file surfaces, command surfaces and notifications.

## Visual direction

Use matte black and graphite as the working canvas, clear white typography, and signal yellow for the primary action and current selection. Use semantic success, warning, error and information colors only to communicate real state. Keep product identity in the brand mark and product-specific content; do not create a competing accent palette for every panel.

## Surface contract

- **Shell:** a stable top bar, compact navigation rail, one dominant workspace and contextual inspectors.
- **Windows:** opaque, legible content surfaces with restrained depth; translucency belongs to shell chrome only.
- **Navigation:** active state is visible by shape, border and position as well as color.
- **Catalogues:** searchable, filterable, keyboard-accessible grids with clear category, description, state and action hierarchy.
- **Files:** readable list rows, predictable selection, visible location, metadata inspector and explicit empty/error states.
- **Settings:** grouped rows with a plain-language explanation, current value and a control sized for its task.
- **Dialogs and command palette:** consistent title/action zones, visible keyboard focus, safe cancel/escape behavior and focus restoration.
- **Notifications and quick controls:** compact, quiet surfaces that never obscure the primary work area for longer than needed.
- **Terminal and evidence:** stable opaque backgrounds, monospaced data, tabular numerals and no decorative translucency over logs.
- **Responsive behavior:** narrow screens collapse secondary rails and inspectors before clipping the work surface.

## Token rules

Use the CSS custom properties defined in `desktop/visual-finish-2027.css` as the finishing layer. Keep spacing on a 4 px base rhythm; use 8/12/16/24/32 px as common steps. Use a 44 px minimum target for frequently used controls. Use a 2 px visible focus ring. Respect `prefers-reduced-motion` and forced-colors mode.

## Change boundaries

This layer is presentation-only. It must not change IPC, app launch routes, file operations, shell commands, system permissions, persistence, network behavior or any application's actual capabilities. Do not imply that a visual card proves an operation is available.

## Acceptance checklist

- [ ] Home/workspace, navigation, app catalogue and app details checked in dark and light themes.
- [ ] File manager, settings, quick controls, notifications, terminal, dialogs and command palette checked.
- [ ] Keyboard focus and tab order checked; status is not communicated by color alone.
- [ ] Loading, empty, disabled, error and success states checked where applicable.
- [ ] 1080p, 4K, compact width, high-DPI scaling and 200% text zoom checked.
- [ ] Reduced-motion and forced-colors fallbacks checked.
- [ ] Screenshots and relevant UI tests attached to the eventual review.

The stylesheet in this change applies to the browser-native Duck/Mora shell. Native Qt, QML, Slint, Tk and application-owned web surfaces require their own adapters against the same semantic roles; this file does not claim to restyle those independent runtimes automatically.

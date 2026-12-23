# Ivan-VHS Workspace Visual Coverage Standard 2027

**Status:** shared visual contract and implementation checklist  
**Reference shell:** Duck / Mora  
**Canonical design reference:** [MORA Design System](MORA_DESIGN_SYSTEM.md)  
**Applies to:** user-facing desktop, web, mobile, editor, workbench, catalogue and settings surfaces across the Ivan-VHS product family.

## 1. Intent

Modernization is complete only when the whole product experience is coherent—not merely its landing screen or dashboard. Every product must cover its working screens, navigation, toolbars, panels, catalogues, inspectors, settings, dialogs, menus, notifications, empty states, loading states, errors and first-run flows.

The family shares a recognizable visual language. Individual products keep their own information architecture and specialist tools; they do not become copies of one generic dashboard.

## 2. Shared visual language

The family baseline is a restrained black / graphite / white / yellow system:

| Semantic role | Baseline | Usage |
|---|---|---|
| Canvas | `#080808` | Main workspace and desktop background |
| Surface | `#151515` | Cards, panels and tool surfaces |
| Raised surface | `#242424` | Menus, popovers and elevated panels |
| Primary text | `#FFFFFF` | Headings and essential content |
| Secondary text | `#E5E5E5` | Descriptions and supporting content |
| Muted text | `#A6A6A6` | Metadata, timestamps and hints |
| Brand accent | `#FFD400` | Selection, focus, key actions and active navigation |
| Structural edge | `#3A3A3A` | Dividers and surface boundaries |

These are semantic defaults, not permission to recolor measurements, imported media, waveforms, data series or status meaning. Keep existing product contracts and supported Light/Dark behavior where they are already part of the product. Map local tokens to these semantic roles rather than creating a competing palette.

Status colors are reserved for status. Green, red, blue and warning tones must retain explicit labels and icons; never use yellow as a substitute for every status.

### Composition

- Establish hierarchy with spacing, typography, alignment and surface depth—not a pile of decorative borders.
- Use a 4 px base spacing rhythm: 4, 8, 12, 16, 24, 32 and 48 px.
- Use consistent corner families: 8–12 px for controls, 12–16 px for cards and 16–24 px for windows and large panels.
- Keep primary work content visually dominant. Navigation, chrome and metadata must not compete with it.
- Use restrained highlights, subtle material separation and a quiet background texture. No constant visual noise, excessive blur, rainbow accents or perpetual animation.
- Use a clear sans-serif hierarchy for interface text and tabular/monospaced numerals for telemetry, logs, code and identifiers.
- Keep application identities distinct through glyphs, naming, iconography, domain-specific layout and carefully chosen geometry—not unrelated accent colors.

## 3. Required anatomy of a working screen

Every substantial application screen should define the following regions where relevant:

1. **Window chrome:** product and view title, window controls, current context and a compact action area.
2. **Primary navigation:** stable destinations, clear current location, understandable grouping and predictable collapse behavior.
3. **Workspace canvas:** the active task, document, data view, editor or preview.
4. **Context panel:** inspector, properties, details, filters or selection information; collapsible without destroying the work area.
5. **Command access:** searchable command palette or equivalent keyboard-accessible action surface.
6. **Status and feedback:** progress, connection/locality, validation and task state, with an explicit textual explanation.
7. **Responsive and density behavior:** reflow or collapse columns before reducing text or hit targets.

Not every screen needs every region. A region must have a clear task purpose; avoid empty chrome inserted only for symmetry.

## 4. Surface coverage matrix

The following is the minimum product-specific inventory. Treat each entry as a real screen or state to inspect—not as a promise that every item is already implemented.

### Duck / Mora desktop

- Desktop overview and workspace switching.
- Application launcher and full application catalogue: category, search, sort, empty and unavailable states.
- File workbench: locations, folders, list/grid views, selection, preview, details and context menu.
- Top bar, sidebar, dock, quick controls, command palette and notification centre.
- Every application window: title bar, resize/focus/minimize/restore/close, nested panels, menus and modal sheets.
- Settings: appearance, wallpaper, display/DPI, accessibility, motion, keyboard, privacy, notifications, workspace and dock behavior.
- System and diagnostic windows, with demonstration data visibly distinguished from measured host telemetry.

### Pytyliki — Processor Lab

- Overview and instrument dashboard.
- CPU/core topology and ISA/capability catalogue.
- Live telemetry, benchmark configuration and benchmark-running state.
- Measurement history, run folders, comparison and evidence/report folios.
- Diagnostics, test catalogues, output/log panels and export flows.
- Preferences for display density, units, refresh behavior, accessibility and reduced motion.

Keep live measurement meaning stable. No decorative recoloring of measurements and no animation inside active benchmark paths.

### Reaper — Language Studio

- Project/workspace browser and recent projects.
- Editor tabs, code canvas, minimap, gutter, diagnostics and inline suggestions.
- Terminal, build/run output, debugger, call stack, variables and breakpoints.
- LSP/DAP status, quick fixes, code actions and diagnostic details.
- Package/module/catalogue browsing, documentation and examples.
- Preferences for editor, typography, keymaps, diagnostics, build targets, panels and accessibility.

Code remains the primary surface. Diagnostics must be scannable; severity, source location and suggested action must not rely on color alone.

### OPlague — Device Workbench

- Read-only device overview and inventory catalogue.
- Device detail, capability and driver evidence panels.
- Scan/inspection configuration, progress, results and failure states.
- Rules/policy catalogue, history, report and export views.
- Settings for scope, privacy, display, accessibility and motion.

Preserve the read-only boundary. UI affordances must not imply device mutation, driver installation or system changes that the underlying product does not perform.

### VentuSample — Audio Workshop

- Sample-pack library, browser, search, filters and folder/catalogue views.
- Generation workspace, source selection, prompt/recipe and job queue.
- Waveform, trim/region selection, audition and metadata panels.
- DSP controls, parameter groups, preset browser and comparison.
- Pack detail, export, batch jobs, progress, errors and settings.

Protect waveform readability and low-latency paths. Decorative motion and painting work must never run in audio callbacks or real-time processing code.

### Kaskad — K3 Research

- Research/workspace overview and project navigator.
- Equation and notebook/editor surfaces.
- Graphs, plots, matrices and other mathematical visualizations.
- Formula, theorem, dataset and method catalogues.
- Experiment runs, comparison, evidence, annotations and export.
- Preferences for notation, precision, units, plot density and accessibility.

Mathematical meaning, labels, scales and precision must survive the visual refresh unchanged.

### SAM — Gatehouse

- Repository and pull-request catalogue.
- Merge queue, queue item detail and conflict/blocked states.
- CI checks, job steps, logs, artifacts and evidence.
- Policy gates, review/approval surfaces and configuration.
- Change history, delivery reports, notifications and preferences.

State must be explicit: queued, waiting, blocked, failed, ready and merged are never represented by color alone. Do not make destructive or merge actions look like casual navigation.

### Kungen — Knowledge / research surfaces

- Knowledge and document catalogue, search and filters.
- Book/research reader, chapter navigation, references and annotations.
- Research results, evidence detail and comparison views.
- Training/material catalogues and progress where such UI exists.
- Reading, typography, export and accessibility settings.

Where a repository component is a library or command-line tool rather than a GUI, apply the standard to its documentation/site interface and do not invent a desktop application.

## 5. Component states that must be designed

Every interactive component must have visually distinct, tested states:

- Resting, hover, pressed, keyboard-focused, selected, disabled and busy.
- Empty, loading, partial, success, warning, failure and offline/local-only states.
- First-run, permission-required, unavailable dependency and recovery states.
- Destructive confirmation, undo opportunity and non-destructive dismissal.
- Dense and comfortable information density where the product supports both.

Use visible focus rings, stable control dimensions and clear text labels. Tooltips are supplemental; they do not replace accessible names.

## 6. Accessibility and motion

- Aim for WCAG AA contrast for text (4.5:1 for normal text; 3:1 for large text and essential graphical boundaries).
- Target at least 44 × 44 logical px for primary interactive targets where platform conventions allow.
- Preserve keyboard operation, tab order, Escape behavior, focus restoration and screen-reader names.
- Respect native DPI, OS text scaling, localization expansion and narrow-window reflow.
- Honor reduced-motion preferences. Use motion only to explain a state change; never to decorate active work.
- Provide a static or low-cost rendering path for Eco/low-power settings.

## 7. Native and web adapters

The semantic contract is shared; rendering remains platform-native:

- **Web:** CSS variables and semantic component classes; no duplicate cascade of competing theme layers.
- **Qt:** QSS adapter mapped to the same semantic roles and sizes.
- **Tk/Ttk:** palette and style adapter; use native scaling and avoid rebuilding widgets merely to animate them.
- **Slint:** named color, spacing, typography and component properties; keep business state separate from presentation.
- **C/C++/Win32:** owner-drawn surfaces only where required; keep hit testing, DPI and accessibility explicit.
- **Reaper Studio:** render descriptors remain contracts; the host renderer owns actual rasterization.

Never put presentation code into kernel code, realtime audio paths, device workers or diagnostic measurement loops.

## 8. Completion gate

A visual modernization slice is complete only when:

- [ ] Every screen in the product inventory has a current-state screenshot and an approved target.
- [ ] Every panel, catalogue, settings page, dialog and application window has been reviewed.
- [ ] All component states in section 5 have been covered where applicable.
- [ ] Keyboard, focus, reduced-motion, contrast, DPI and localization checks pass.
- [ ] No product capability, device action, telemetry source or data meaning was implied or changed by decoration.
- [ ] The native/web adapter is connected to the real entry point, not merely present as an unused theme file.
- [ ] Regression tests and a manual interaction pass cover the changed surfaces.
- [ ] The final report separates implemented, verified, partial and not-yet-built screens.

A theme file, concept image, mock window or catalogue manifest alone does not establish completion. The standard is intentionally evidence-based: no screen is called finished until the real surface is connected and checked.

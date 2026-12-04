# MORA — Adaptive Shell Control v1

**Product identity:** MORA  
**Canonical browser shell:** `ecosystem/mora/`  
**Control engine:** `ecosystem/mora/shell-control.js`  
**Persisted contract:** `mora.shell-control.v1`  
**JSON Schema:** `schemas/mora-shell-control.v1.schema.json`  
**Status:** implemented in the browser/reference shell; native OS session switching remains a separately gated capability.

## 1. Design intent

MORA is one visual language for Desktop, Mobile and Tablet. It does not fork into separate visual brands.

The design translation is:

- **Cable / Deadpool 2:** mechanical confidence, industrial materials, strong functional hierarchy and robust controls.
- **Jack Harper / Oblivion:** clean futuristic geometry, pale surfaces, restrained overlays and precise spacing.
- **Ging Freecss / Hunter × Hunter:** exploration-first navigation, discoverable information and flexible work surfaces.
- **Shanks / One Piece:** calm authority, disciplined contrast and reserved deep-red accent.
- **Windows Mobile 2003 / Pocket PC:** Today-oriented glance surface, clear Start/launcher entry, contextual command actions, direct navigation, hardware input and secondary press-and-hold affordances.
- **Windows XP:** friendly information architecture, rich but legible blue surfaces, dimensional window chrome, clear Start/task navigation and carefully restrained gradients.

The historical platforms are interaction and visual references. MORA is not constrained to their display sizes, input assumptions or security model.

## 2. MORA profiles and themes

The identity is always MORA. A profile changes the visual accent and material character; it is not a second design system.

| Profile | Influence | Presentation |
|---|---|---|
| Classic XP | Windows XP | Clear blue accent, friendly dimensional surfaces and familiar task/navigation cues |
| Tactical | Cable + Ghost archetype | Graphite, steel, muted cyan and precise information hierarchy |
| Explorer | Ging Freecss | Natural green accent, discovery cues and flexible information surfaces |
| Sovereign | Shanks | Restrained crimson accent, calm contrast and reduced visual noise |

Themes remain **MORA Light** and **MORA Dark**. The profile and theme are orthogonal: for example, Classic XP can be used in either theme.

## 3. Shell layers

The resolver treats the shell as independently configurable layers:

1. **Theme** — auto, light, dark.
2. **Profile** — classic, tactical, explorer, sovereign.
3. **Layout** — automatic, mobile, tablet, desktop.
4. **Density** — automatic, compact, comfortable, relaxed.
5. **Navigation** — automatic, classic, rail, bottom.
6. **Windowing** — automatic, single, tiled, floating.
7. **Material** — automatic, glass, matte, solid.
8. **Motion** — system, full, reduced.
9. **Wallpaper** — auto, XP Blue, Graphite, Field, Minimal.
10. **Icons** — auto, classic, outline, solid, minimal.
11. **Typography** — auto, compact, standard, large.
12. **Window chrome** — auto, classic XP, minimal, compact.
13. **Dock position** — auto, bottom, left, right, top.
14. **Dock size** — auto, compact, standard, large.
15. **Input mode** — auto, touch, pointer, hybrid.

Changing one layer does not mutate unrelated preference domains. Every layer participates in the same Auto/Hybrid/Manual resolver and the same import/export profile. Configuration is versioned, allowlisted and stored under `dakos.mora.shell-control.v1`, separate from the existing MORA workspace preference record.

## 4. Three control modes

### Automatic

MORA resolves each adaptive layer from the available window, input features, operating-system appearance preference, reduced-motion/reduced-transparency preferences and power-saving hints. It does not infer a layout from a marketing device label.

### Manual

The user selects each layer directly. A layer left as `auto` or `system` continues to follow its environment signal; selecting a concrete value fixes it. Accessibility constraints remain higher priority than aesthetic preferences.

### Hybrid

Each field can be individually locked. Locked fields follow the selected value; unlocked fields continue to adapt automatically. This is the recommended mode when a user wants automatic reflow without losing control over a chosen theme, density or navigation model.

## 5. Automatic layout resolution

The browser shell evaluates the current application viewport in CSS pixels:

| Available width | Default layout |
|---:|---|
| below 600 px | Mobile |
| 600–839 px | Tablet |
| 840 px and above | Desktop |

This is a MORA default, not a device detector. Real layout can change when a desktop window is narrowed, a tablet is rotated, split-screen is activated or a foldable changes its available area.

Other automatic defaults:

| Layer | Resolution |
|---|---|
| Density | Compact below 600 px or with power-saving hint; relaxed at very wide/high viewports; otherwise comfortable |
| Navigation | Bottom on narrow/touch-first windows; rail at medium widths; classic at desktop width |
| Windowing | Single on narrow windows; tiled at medium widths; floating at desktop width |
| Material | Solid when transparency reduction/power saving is requested; matte on narrow touch-first layouts; otherwise glass |
| Theme | Operating-system light/dark preference |
| Motion | System preference, with reduced motion always taking precedence |
| Wallpaper | Follows the MORA profile: XP Blue / Graphite / Field / Minimal |
| Icons | Filled glyphs for touch-first contexts; classic grammar for pointer use |
| Typography | Standard by default; user can pin compact or large |
| Window chrome | XP-style chrome for Classic; compact for Tactical; minimal for Explorer/Sovereign |
| Dock position | Bottom by default; left rail for medium-width pointer contexts |
| Dock size | Large on touch-first contexts; standard for pointer contexts |
| Input mode | Touch, pointer or hybrid based on available input signals |

The resolver receives normalized signals and has conservative fallbacks when browser APIs are unavailable.

## 6. Fast reconfiguration and recovery

A user action updates a bounded configuration object, validates it, persists it locally and applies one resolved set of root-level presentation attributes. The CSS layer reflows the desktop canvas, navigation, workspace cards and window surfaces from those attributes.

The state is deliberately data-only. Imported/exported configuration contains enums and locks; it cannot contain executable JavaScript, arbitrary shell commands, paths or CSS.

The browser shell supports exporting a MORA shell profile as JSON. Invalid stored data is normalized to defaults. If persistent storage is unavailable, the current session can still apply the configuration, but the UI reports that the change is not persistent.

## 7. Pocket PC interaction rules retained

- Keep a Today-like glance surface for time, status, next actions and recent work.
- Keep a single, predictable entry point to applications and system commands.
- Keep a context command area close to the current task.
- Keep press-and-hold as an optional secondary path, never the only path.
- Support keyboard, touch, pointer, stylus and physical controls where the platform exposes them.
- Preserve clear focus, actionable labels, predictable Back/Escape behaviour and a compact information hierarchy.
- Do not reproduce old small hit targets or require stylus precision for primary actions.

## 8. Windows XP visual principles retained

- Friendly blue/white surfaces and controlled gradients in Classic XP profile.
- Clear window titles and unmistakable window controls.
- Strong visual distinction between primary action, selection, focus and system status.
- Dimensional surfaces only where they help establish hierarchy.
- Avoid universal glass, ornamental gradients on every element or decorative effects that reduce legibility.

## 9. Safety, accessibility and non-goals

Accessibility preferences are not cosmetic toggles. Reduced motion and reduced transparency from the operating system override profile choices. Responsive touch targets and keyboard focus remain mandatory.

The browser shell's current implementation can control its own presentation. It does **not** claim to:

- switch the host operating system's active desktop session;
- replace the DAK kernel compositor or window manager;
- control kernel scheduling, graphics drivers, firmware, power plans or physical devices;
- install or unload native shell services;
- enforce process-level privileges or sandbox permissions.

Those require a native MORA host adapter plus DAK session, compositor, input, display, accessibility and capability services. The existing DAK session-switch contract remains the governing safety pattern: prepare → start candidate → health-check → commit or rollback, with a recovery checkpoint and safe fallback. A session switch must be rejected when required services or capabilities are missing.

## 10. Verification

The pure resolver tests are in `tests/mora-shell-control.test.mjs`. They cover schema normalization, breakpoint boundaries, light/dark system preference, touch-first behavior, manual/hybrid lock semantics, accessibility precedence, persistence failure and presentation attribute application.

The browser shell pre-cache manifest includes `shell-control.js`; its cache namespace is bumped so offline installs receive the new resolver. The root Node test suite also asserts that the JSON Schema, resolver field registry and hybrid lock allowlist remain identical.


## 11. Platform adapters

- `ecosystem/mora/` is the current executable browser/PWA shell and contains the live Auto/Hybrid/Manual controller.
- `mobile/DAK_ANTHEM_VISUAL_SYSTEM_V1.md` defines the DAK ANTHEM mobile ergonomics and semantics as a MORA platform profile.
- `mobile/anthem.tokens.css` maps mobile component tokens onto MORA semantic colors and profile accents while retaining touch-first geometry.
- `desktop-native/` is a separate Qt 6 host-native desktop adapter. The current shell-control implementation does not yet persist or apply its fourteen fields inside that native Qt application.
- A complete native DAK ANTHEM mobile launcher/compositor is not present in this repository revision. The responsive MORA browser shell is not presented as a native mobile OS.

The next native integration stage should consume the same `mora.shell-control.v1` contract through platform adapters, not fork the design rules or invent a second configuration schema.


## 12. Retro-Future shell material layer

MORA Desktop and DAK ANTHEM consume the shared Retro-Future Luxury UI language defined in `docs/RETRO_FUTURE_LUXURY_UI_STANDARD_V1.md`. The new material pass is deliberately token-based: graphite/titanium structure, narrow edge glints, restrained smoked chrome and tactile selected/pressed states. Classic XP retains the most visible dimensional blue window chrome; Tactical stays graphite/cyan, Explorer keeps its natural green signal, and Sovereign reserves crimson for its restrained accent.

The Control window now exposes the complete fourteen-field registry, not merely the initial seven layout fields. The DAK ANTHEM token adapter adds a Today rail/hero, mobile command bar, softkey controls and module tabs. These are presentation contracts; they do not imply the presence of a native DAK mobile compositor, privileged session switcher or hardware provider.

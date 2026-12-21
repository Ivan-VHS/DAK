# MORA Design System

**Scope:** MORA desktop shell and shared application surfaces across desktop, tablet and mobile layouts.  
**Canonical tokens:** `mora/theme.json` · **Browser shell:** `ecosystem/mora/` · **Schema:** `mora.theme.v1`.

MORA is the single visual and interaction system for the desktop workspace. Its two supported appearance modes are **MORA Dark** and **MORA Light**. They share component geometry, hierarchy, semantics, focus behavior and interaction contracts; only semantic color tokens and material contrast change.

## Foundations

- **Hierarchy first:** navigation, page title, primary task, supporting context and secondary actions must be visually distinguishable without relying on color alone.
- **Content before chrome:** the current task takes priority over decoration, status chrome and dashboard ornament.
- **One source of truth:** palette, shape, spacing and motion tokens live in `mora/theme.json`. CSS consumes semantic roles; component styles do not create competing palettes.
- **Honest state:** unavailable, simulated, planned and unmeasured capabilities are labelled. Never display static connectivity, battery, health, latency, security or success values as live telemetry.
- **Progressive materials:** glass/blur is decorative only. Every surface has an opaque fallback; reduced-transparency mode removes blur.

## Semantic tokens

Every mode defines: `canvas`, `page`, `surface`, `elevated`, `text`, `secondary`, `muted`, `brand`, `brandHover`, `onBrand`, `border`, `selection`, `selectionText`, `focus`, `success`, `warning`, `danger` and `info`.

- Brand yellow is reserved for primary actions, current selection and focus—not errors or ordinary body text.
- Success is green; warning is amber; danger/destructive is red; information is blue.
- Every status uses text or an icon in addition to color.
- Normal text meets WCAG 2.2 AA contrast (4.5:1); large text and non-text UI indicators meet at least 3:1. Test composited surfaces, not only token pairs.

## Typography and geometry

- Base text is 16 CSS px (1 rem), with body line-height 1.5. Do not scale the root font to imitate display typography.
- Use a compact type scale: 12/14 px metadata, 14 px supporting copy, 16 px body/control labels, 20–28 px section titles. Display clocks may scale fluidly but must not dominate small screens.
- Use a 4 px spacing base and 4/8/12/16/24/32/48 px steps.
- Touch targets are at least 44 × 44 CSS px. A compact glyph may sit inside a full-size hit area.
- Use consistent modest radii; avoid rounding every nested content surface independently.

## Interaction and accessibility

- Every control has a programmatic name, visible focus, logical tab order and a keyboard-operable action.
- Use native buttons for actions, links for navigation, labels for inputs, fieldset/legend for related option sets and dialog semantics for modal decisions.
- Focus remains visible on buttons, links, text fields, selects and custom controls. Hover, focus, selected and disabled states are distinct.
- Escape closes the topmost dialog/window where appropriate and focus returns to its invoking control.
- Validation appears beside the affected field or in an announced status region. Errors identify the problem and the next action; never use color alone.
- Avoid hover-only information and drag-only interactions. Provide a keyboard path for movable/resizable surfaces.
- Respect `prefers-reduced-motion`, the user Reduced Motion preference and Reduced Transparency preference. Avoid decorative animation loops and continuous status pulses.

## Responsive layout

- Desktop: use available width for task content; panels may collapse and scroll independently without hiding controls.
- Tablet: reflow multi-column workspaces before text or controls become cramped.
- Mobile: use a single-column content flow, reachable actions, safe-area padding and scrollable windows. Never lock the page or crop a long form behind `overflow:hidden`.
- Use fluid sizing and `minmax(0, 1fr)`; prevent long names, formulas, URLs and diagnostic text from forcing horizontal overflow.
- Support 320 CSS px viewport width and OS/browser text zoom without loss of content or functionality.

## Jora Formula Studio

- Group feature selection, naming/locales, target languages, graph options and output preview into labelled sections.
- Use explicit defaults and show validation before exporting. Editing any input invalidates the previous preview/export.
- Explain pending language adapters and preview-only boundaries before export.
- Export remains disabled until a valid composition exists. The live preview announces state changes without stealing focus.
- Browser composition never implies process launch or application installation.

## Completion gates



## Mora 2027 visual refresh

**Current implementation profile:** `Mora 2027 · Graphite and Signal Gold`, defined by `design-system/dak-mora-2027.json` and `design-system/dak-mora-2027.css`. This versioned supplement supersedes the older Imperial Noir & Glass material and neon-acrylic treatments for new and migrated Mora shell surfaces; those descriptions remain historical context only.

The profile tile is deliberately a local session summary: it shows the number of currently open Mora windows and opens Control. It does not imply an authenticated Duck account, online presence, hardware health, achievements or a gamerscore. Favorites are stored in the browser's local profile under a versioned key; they are not synced to a remote account.

App cards open the existing panel by its registered app ID. They do not launch arbitrary executables or claim native operating-system process control. Any native launch path must remain separately permissioned and implemented by an appropriate Duck service.


## Screen and viewport targets

The desktop is responsive to CSS viewport size rather than assuming one fixed monitor resolution. The current layout profiles cover:

| Class | Target examples | Layout behavior |
|---|---|---|
| 8K / 5K | 7680×4320, 5120×2880 | Wider centered workspace, larger type, launcher cards, dock and windows |
| 4K / UHD | 3840×2160, 4096×2160 | Expanded three-column desktop, wider app rail and native-size panel surfaces |
| QHD / WQHD | 2560×1440, 3440×1440 | Fluid desktop width with a larger central workspace |
| Full HD | 1920×1080, 1920×1200 | Standard three-column desktop and readable floating application windows |
| Compact desktop / laptop | 1366×768, 1440×900 | Two-column layout, independently scrollable app region and reduced vertical chrome |
| Tablet | 1024×768, 1180×820 | Touch-sized controls and reflowed workspace |
| Phone | 390×844, 360×800, 320×568 | Single-column document flow, horizontal launcher rail and safe-area-aware dock |

Wide desktop layouts use three columns; 16:10, 3:2 and 4:3 workspaces use a two-column composition to protect the central content width. Short landscape viewports reduce vertical spacing instead of clipping the launcher or dock. The shell uses dynamic/small viewport units where browser chrome can change the visible height, and includes safe-area insets for notched devices.

The 8K profile intentionally caps the centered working surface rather than stretching controls across the entire wall. Typography and cards grow with resolution but stop at readable maximum sizes. Application windows remain bounded by both viewport width and height. On small screens, the page becomes scrollable, while app windows and dialogs stay within the visible viewport.

Touch-first devices keep their primary controls at or above 44 CSS pixels. When seven dock shortcuts cannot fit in a narrow viewport, the dock scrolls horizontally instead of shrinking the hit areas.

## Application-scoped visual profiles

MORA may host first-party applications whose content has a distinct visual vocabulary. Such profiles are strictly local to their owning application root and must not redefine the desktop shell palette, global preferences, launcher, dock, or native window material.

**AETHER-WIN03 / Spectre-K** is one such app-scoped profile. Its Void Black, Luna Blue, Kable Yellow and Ghost Cyan values are permitted only inside `.aether-win03`; the Ging and Shanks accents remain profile-specific semantic accents inside that app. The app's MORA Light / MORA Dark switch changes only the app root and does not change the user's MORA shell appearance. Application content may use its own branded colours, while shell chrome remains MORA black, white and gold.

App-scoped exceptions must keep local state namespaced, avoid external runtime dependencies, preserve focus and touch-target contracts, honor reduced motion, and document any unavailable device or system capabilities. A visual motif never implies a native service or privileged permission.

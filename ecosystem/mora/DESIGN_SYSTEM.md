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

1. Both MORA themes load from the canonical schema and preserve semantic color meanings.
2. No missing shell asset imports; the local host resolves every referenced asset.
3. Keyboard navigation, visible focus, accessible names, 44 px targets and Escape behavior are verified.
4. Content and dialogs work at 320, 390, 768, 1024 and 1440 CSS px without clipped content or accidental horizontal scrolling.
5. Reduced Motion and Reduced Transparency preferences work.
6. No fictitious live telemetry or unsupported completion states are shown.
7. Automated unit, contract and browser smoke checks pass; unrun real-device checks are explicitly reported as unverified.

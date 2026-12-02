# Mora Design System

**Canonical source:** DuckOS / Mora · **Schema:** `mora.theme.v1` · **Maintainer:** Ivan-VHS.  
**Palette set:** Obsidian Solar, Graphite Gold, Ivory Signal, Carbon Signal and Slate Signal.

Mora is the shared desktop identity for the Ivan-VHS application family. The shell owns wallpaper, workspace navigation, application catalogue, status area and app presentation. Each native tool keeps its specialist layout and product indicators while sharing semantic surfaces, spacing, typography, focus, motion and a restrained material language.

## Visual direction

Mora uses the Imperial Noir & Glass foundation: near-black structural surfaces, graphite elevation, white content and gold for primary action and focus. The desktop keeps a deep, near-black radial workspace with a restrained vertical fold rhythm; folds use tonal black, graphite, white highlights and yellow edge light. The palette is not user-switchable and the shell does not retain alternate Amber, Dark or Light modes.

The target composition is approximately 65% black, 25% white/graphite and 10% yellow. These are visual balance targets, not a requirement to recolor imported media or user content. Application identities share the same yellow accent; application meaning comes from names, glyphs and labels rather than a rainbow of per-app colors.

The standard workspace remains visually stable at the centre. Secondary content and controls are arranged symmetrically around it; decorative treatment never obscures task content.

### Scoped editorial material

Gazette is an application-scoped exception for long-form reading: its content surface uses tactile parchment, printed-ink typography, ruled columns, paper-edge shading and restrained physical depth. Those material tokens belong only to the editorial application; they do not create a second Mora desktop palette or recolor other applications. Text remains selectable, links remain explicit, and motion obeys the shared reduced-motion preference.

## Semantic palette

| Token | Value | Role |
|---|---|---|
| Page | `#050505` | Desktop background |
| Surface | `#101010` | Primary panel |
| Elevated | `#181818` | Secondary panel |
| Text | `#FFFFFF` | Main copy |
| Secondary | `rgba(255,255,255,.70)` | Supporting copy |
| Muted | `rgba(255,255,255,.40)` | Quiet metadata only |
| Brand | `#FFD700` | Primary action and selection |
| Brand hover / focus | `#FFE45C` | Hover and keyboard focus |
| Brand text | `#050505` | Text on yellow |
| Secondary accent | `#FFD700` | Shared application accent |
| Border | `#3A3A3A` | Structural edge |
| Selection | `#3A3100` | Selected surface |
| Alert | `#FFD700` | Alert marker, accompanied by text and an icon |

### Warm focus and alerts (6)

| Token | Value | Role |
|---|---|---|
| Lemon Highlight | `#FFF066` | Focus ring, keyboard focus and hover highlight |
| Sun Amber | `#E6B800` | Secondary brand intensity and warm gradient depth |
| Deep Saffron | `#B38600` | Accent shadow, edge light and depth |
| Dark Ochre | `#5C4400` | Restrained warm selected surfaces and warning backing |
| Warm Honey | `#FFC42E` | Warning, attention and pending states |
| Signal Red | `#FF473A` | Critical error, recording/stop and destructive state |

### Cool diagnostics and separation (6)

| Token | Value | Role |
|---|---|---|
| Neon Lime | `#8CE63C` | Success, ready and confirmed state |
| Deep Pine | `#2E5918` | Background for success badges and safe-state indicators |
| Ice Cyan | `#5CE1E6` | Information, device presence and synchronized state |
| Cobalt Accent | `#3B82F6` | Links, secondary actions and navigable paths |
| Night Sapphire | `#16294A` | Inspector, information and diagnostic surfaces |
| Storm Graphite | `#1F2633` | Cool neutral panels for tools and separation of planes |

### Status and contrast rules

| State | Foreground | Surface |
|---|---|---|
| Success / ready | `#8CE63C` | `#2E5918` |
| Warning / pending | `#FFC42E` | `#5C4400` |
| Critical / error | `#FF473A` | `#040404` or a restrained red-tinted overlay |
| Information / connected | `#5CE1E6` | `#16294A` |
| Link / navigation | `#3B82F6` | `#080808` |

The selected foreground/background pairs meet WCAG AA for normal text: yellow on page 13.99:1, honey on ochre 5.78:1, signal red on page 5.93:1, lime on pine 5.28:1, cyan on sapphire 9.22:1 and cobalt on page 5.45:1. Disabled steel is intentionally reserved for disabled controls, not normal body copy.

Hue is never the only state signal: warnings, errors, success and information retain a word label, icon or explicit status copy. Primary actions and application identity remain Duck yellow; semantic colors are used only where their meaning is clear.

`mora/theme.json` is the canonical versioned source. Its `colorScale` records the 3 base colors and all 22 additions; `palettes.duck` resolves those values into named interface roles. There is still exactly one palette, `duck`. The same tokens are mirrored in CSS custom properties and the native Tk palette; native toolkit adapters must preserve the semantic names and contrast pairs.
  
## Composition and geometry

- Keep the app launcher centred and give it the strongest visual hierarchy; place clock and widgets in quieter side columns.
- Use original low-contrast folds and a restrained radial background; avoid bright gradients behind text.
- Represent applications with consistent, centred glyph tiles and readable labels rather than large promotional cards.
- Use Soft Glass sparingly: translucent graphite surfaces, a subtle border and modest blur, with flat content inside.
- Keep controls crisp and backgrounds quiet; depth comes from light separation, not heavy shadows.
- Keep top controls compact and grouped. Put progress, discrete ticks and critical markers at the lower boundary instead of floating over work content.

## Glass and depth

- Canvas: `#050505`; shell: `#070707`; primary panels use translucent graphite over a stable dark fallback.
- Apply adaptive blur (12–20 px) and restrained saturation only where backdrop filtering is supported.
- Use fine light borders (`rgba(255,255,255,.14)`), soft inset highlights and low-contrast shadows; never turn gold into a large-area background.
- Keep text and critical controls opaque and crisp above glass layers.

## Motion

Use restrained iOS-inspired motion without copying proprietary interface assets: 140–180 ms for direct feedback, 200–240 ms for app interactions and 260–300 ms for window transitions. Prefer a short ease-out curve with a slight spring, small scale/opacity changes and no exaggerated bouncing. Avoid random movement, strobing, flashing gradients and perpetual ambient motion.

A stable centre may frame peripheral markers. Progress uses a linear track and discrete ticks with an explicit position; state must also be represented semantically.

OS reduced-motion preferences and the Mora Reduce Motion setting override decorative movement. Disable nonessential transitions and smooth scrolling when reduced motion is requested. The Eco profile suppresses blur-heavy surfaces and background detail.

## Geometry, scale and interaction

Mora's browser workspace uses a searchable start menu, three local workspaces, a bottom dock, system quick controls, notifications and draggable application windows. Windows support focus/z-order, minimize, maximize/restore and close. File operations and terminal commands remain scoped to the virtual workspace until DuckOS supplies a permissioned native filesystem and process service.

Quick-panel indicators for Wi-Fi and Bluetooth are presentation-only; they do not toggle physical radios. The System Overview bars are simulated demo values, not kernel telemetry. Browser-side settings remain preferences, not hardware or kernel controls. See [Interactive Mora workspace](docs/MORA_INTERACTIVE_WORKSPACE.md) for the complete behavior and validation boundaries.

- Spacing follows 4, 8, 12, 16, 24 and 32 px.
- Window corners: 18–24 px; cards: 14–18 px; controls: 9–12 px.
- Interactive targets are at least 44 × 44 px where the platform allows.
- Preserve visible keyboard focus, labels, tab order, Escape handling, native DPI and text scaling.
- Use a font stack with broad Cyrillic coverage: Segoe UI, Noto Sans, Arial, then the system sans-serif fallback.
- Render Russian and Ukrainian glyph sets without substituting missing characters or changing the underlying app/file identifiers.
- The command palette, locale selector and dynamic window labels must remain keyboard and screen-reader discoverable.
- Keep the centre stable as layouts reflow; at narrow widths, collapse columns instead of shrinking text or hit areas.

## Typography

Mora keeps **Inter / Segoe UI / system sans-serif** for the main interface. The calligraphic set is an accent layer, not a replacement for controls, dense text or system status.

- Display / brand: **Lobster**, then **Pacifico** as an optional local fallback.
- Cyrillic handwritten accents: **Caveat**, **Marck Script** and **Bad Script**.
- Large expressive lettering: **Comforter** and **Comforter Brush**; use sparingly.
- Latin-only ornament: **Great Vibes**, **Alex Brush**, **Allura**, **Pinyon Script**, **Italianno**, **Parisienne** and **Herr Von Muellerhoff**. Apply only to Latin text.
- Code and numeric content keep their existing monospace/tabular treatment.

The CSS stacks reference locally installed font families and do not fetch Google Fonts at runtime. This preserves Mora's offline behavior. Until licensed font files are bundled with their original notices, missing families fall back to the browser's local generic fonts. The complete approved set and redistribution rules are in [Calligraphic Typography](docs/CALLIGRAPHIC_TYPOGRAPHY.md).

## Integration contract

`mora/theme.json` is the portable token source. Native adapters may expose toolkit-specific aliases, but must preserve the same semantic values and contrast. Applications must not fetch CSS or theme data from a network at runtime.

The primary Mora desktop surface is a host-native Qt 6 Widgets application. Its application windows are real top-level host windows managed by the host operating system; the shell does not embed Qt WebEngine, WebView, HTML or browser-rendered application windows. The native shell reads the shared local catalogue and never executes manifest-provided command strings.



## Figma source integration

The supplied source register and per-surface adoption gates live in
[FIGMA_VISUAL_INTEGRATION_2026.md](docs/FIGMA_VISUAL_INTEGRATION_2026.md).
Figma sources are references, not permission to flatten screens or replace
native interaction patterns.


## Industrial Glass & Digital Physics

The shell uses the normative [DuckOS Industrial Glass & Digital Physics v1](docs/INDUSTRIAL_GLASS_DIGITAL_PHYSICS_V1.md) contract. The material uses a 78% dark content fill / 86% modal fill, 18px / 22px blur, local monochrome grain, a shared top-left specular rim and opaque fallbacks. Hard controls remain solid and crisp.

The shared geometry is architectural: system windows/cards use an 8px radius, controls use 6px. Motion is token-driven, interruptible and capped at 280ms for decorative transitions. Reduced Motion and Reduced Transparency preferences resolve to stable poses and opaque materials. Mora browser styling is not a claim of native compositor/GPU implementation; Reaper policy and future native rendering must keep the same contracts.


The canonical text hierarchy uses white alpha rather than a parallel grey palette: primary 100%, secondary 70%, tertiary 40%. Tertiary text is reserved for nonessential metadata; important labels and instructions must retain WCAG AA contrast.

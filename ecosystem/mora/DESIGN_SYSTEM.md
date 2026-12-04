# MORA Unified Design System — Retro-Futuristic Computing

**Canonical source:** DAKOS / Mora · **Schema:** `mora.theme.v1` · **Maintainer:** Ivan-VHS.

MORA is the unified visual language for desktop, mobile and tablet shells across the Ivan-VHS ecosystem. Its visual language combines the human clarity of Windows XP, the direct Pocket PC interaction model, engineered industrial surfaces, clean futuristic geometry, exploration-led navigation and calm authority. It is one design system with responsive platform profiles—not a collection of separate visual brands.

## Identity and semantic palette

MORA has two themes—**MORA Dark** and **MORA Light**—and four optional visual profiles inside the same identity: Classic XP (blue), Tactical (graphite/cyan), Explorer (natural green) and Sovereign (deep crimson). The underlying semantic roles remain stable across profiles: success is green, danger is red, information is blue and warning is amber/gold. Profiles alter the brand accent and material character; they never redefine status meaning.

MORA Dark uses a near-black graphite canvas with layered acrylic and steel surfaces; MORA Light uses clear sky-blue/white surfaces with restrained blue depth inspired by Windows XP Luna. Depth comes from controlled translucency, thin borders, soft shadows and local highlights. The active profile supplies the primary accent. Metallic gold may remain a restrained material reflection, but it is not a mandatory universal action color.

The composition remains content-first: dark material structure frames the work area, a narrow glint marks the active plane, and cards/windows retain readable text and predictable boundaries. The browser reference may use CSS backdrop filtering; the Qt host adapter uses translucent native widget surfaces and painted highlights. Neither claims a compositor-level blur effect.

Application identity comes from names, glyphs and labels rather than per-app rainbow colours. Imported media and user content are not recoloured. Status meaning stays semantic: success green, danger red, information blue, warning gold—with labels and icons in addition to colour.

## Semantic palette

| Token | Dark default | Role |
|---|---|---|
| Canvas / page | `#0D141A` | Structural workspace |
| Surface | `#151E27` | Primary panel and window content |
| Elevated | `#263541` | Raised surface and active group |
| Text | `#E7EDF2` | Main copy |
| Secondary | `#AEBCC8` | Supporting copy |
| Muted | `#8FA2B1` | Secondary metadata |
| Classic profile accent | `#2675BC` | Classic XP selection, focus and primary action |
| Classic accent hover | `#76BDED` | Interactive highlight |
| Border | `#354A5C` | Structural edge |
| Selection | `rgba(38,117,188,.22)` | Profile-tinted selected surface |
| Success | `#728B73` | Positive system status |
| Danger | `#B84D49` | Error or critical state |
| Information | `#56A8D9` | Informational state |
| Warning | `#D3A15B` | Warning state |

### MORA profile accents

| Profile | Accent | Character |
|---|---|---|
| Classic XP | `#2675BC` | Familiar blue, dimensional controls and friendly surfaces |
| Tactical | `#00B8D4` | Spectre cyan, graphite and industrial precision |
| Explorer | `#668E5E` | Field green and discovery-oriented information |
| Sovereign | `#B9575B` | Restrained crimson and quiet authority |

Normal text and controls target WCAG AA contrast (4.5:1); primary body copy targets 7:1 where practical. Meaning is never communicated through hue alone: status and alert states retain explicit labels, icons and text.

`mora/theme.json` remains the versioned source for legacy material, shape and motion parameters. The responsive shell's semantic colors are resolved by the MORA Light/Dark and profile cascade in `styles.css`; legacy theme loading must not write those color tokens inline.

`mora/theme.json` continues to define material fill metadata, opacity, blur, grain, specular response and border independently. The active shell material mode (glass, matte or solid) can constrain blur and transparency without changing the semantic color profile.

- Build depth from layered charcoal planes, a soft radial field and a restrained asymmetrical gold reflection.
- Translate vertical cloth folds into a few low-contrast, curved structural lines; keep them behind the content layer.
- Use ring and quarter-circle geometry as clipped panel accents, progress tracks, compact app glyph containers and window overview thumbnails—not as oversized decorative controls.
- Use dune-like curves only as broad workspace transitions or empty-state separators; preserve straight alignment for toolbars, tables and data entry.
- Put a single thin gold glint on the active surface edge. Do not outline every card in bright gold.
- Keep the foreground crisp; background highlights may soften with distance. Material effects never obscure focus rings, text or hit targets.
- Maintain a stable work area and compact groups. Progress and critical markers sit at clear boundaries rather than floating over task content.

## Figma material-to-shell mapping

| Reference family | Adapted shell form |
|---|---|
| Складки света | Low-contrast curved desktop folds and directional edge reflections |
| Медное стекло | Translucent charcoal planes, ring-like clipping and a fine gold rim |
| Тихие дюны | Quiet workspace separators and empty-state silhouettes |
| Световые поля | Local radial illumination for active panels and launcher surfaces |
| Пластика форм | Quarter-circles and overlapping geometry in app tiles and window overview cards |
| Янтарная ночь | A single thin gold edge on the active surface |

The source is [a Figma material library](https://www.figma.com/design/RWjphsEdITgECaS8G31o9H/Untitled?node-id=0-1), not a completed UI kit. Its compositions are translated as local CSS/SVG and Qt-painted primitives, not imported as full-frame image backgrounds. Copper/amber reflections are recoloured as low-opacity gold and do not create a second accent palette.

Nested backdrop-glass depth is capped at two. Text contrast is checked on the composited surface. Corner radii are architectural: windows/cards 6 px, controls 4 px.

## Shell material and control contract

The shell uses neutral surfaces for ordinary content and the active MORA profile accent for focus, selection and primary actions. Accent-tinted panels are reserved for selected or hovered states; default cards, docks and window chrome remain quiet so application content stays visually dominant.

Glass surfaces must retain a readable solid fallback when backdrop blur is unavailable. Separate depth through surface tone, a restrained border and shadow rather than increasing saturation. Keep status text neutral; use a gold marker alongside a readable label for active or selected state.

The top status area, navigation rail, application catalogue and dock form one consistent shell hierarchy. Dock shortcuts and frequent controls target at least 44 × 44 px where the viewport allows. Narrow layouts keep those targets intact and permit horizontal dock scrolling instead of compressing controls. Keyboard focus uses the brand-hover token and remains visibly distinct from hover and selection.

The native Qt host and browser preview share this material contract. The browser preview remains a compatibility surface; it must not be presented as the kernel-owned DuckOS compositor or as a substitute for native application windows.

## Geometry, scale and interaction

- Spacing follows 4, 8, 12, 16, 24 and 32 px.
- Window corners: 18 px; cards: 14 px; controls: 8 px. Use 4/8/12/16/24/32 px spacing.
- Interactive targets are at least 44 × 44 px where the platform allows.
- Preserve visible keyboard focus, labels, tab order, Escape handling, native DPI and text scaling.
- Keep the centre stable as layouts reflow; at narrow widths, collapse columns instead of shrinking text or hit areas.

## Quality gates

`mora/theme.json` supplies legacy material/geometry/motion parameters; MORA Light/Dark and profile tokens are shared shell-level semantic tokens. Native adapters may expose toolkit-specific names but must preserve semantic roles and contrast. The shell may read local theme assets; it must not fetch CSS or theme data from a remote server at runtime. Browser backdrop filters are progressive enhancement; native Qt panels use translucent fills and painted edge lighting rather than claiming compositor blur.

The primary Mora desktop surface is a host-native Qt 6 Widgets application. Its application windows are real top-level host windows managed by the host operating system; the shell does not embed Qt WebEngine, WebView, HTML or browser-rendered application windows. The native shell reads the shared local catalogue and never executes manifest-provided command strings.

The browser implementation remains available as a reference/compatibility preview, not as the native desktop. The Qt host adapter is still distinct from the DAKOS kernel desktop: Stage 1 does not launch user processes, and a kernel-owned compositor, input service, font stack, accessibility bridge and capability broker remain separate D8 work.


## Blade launcher and dashboard interaction

The Mora desktop uses a horizontal, focus-led application rail inspired by console blade navigation. Channel buttons filter the existing application registry: all apps, local favorites, creation, games, media, tools and system utilities. The selected card grows slightly and receives the Duck-yellow focus surface; neighboring cards remain graphite. This is a navigation treatment over the existing Mora panels, not a second application catalogue.

The rail supports pointer, touch scrolling and keyboard operation. Left/Right move between cards, Home/End jump to the first/last card, **A** opens the selected panel, **X** toggles its local favorite state and **Y** opens accessible details. Enter activates the focused native button. Escape closes the details dialog or the top Mora window. The shell honors reduced-motion preferences when scrolling.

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


## MORA Shell Control v1 — adaptive presentation profiles

The shell is still one identity: **MORA**. The browser shell now supports MORA Light and MORA Dark as themes, plus the Classic XP, Tactical, Explorer and Sovereign visual presets. These presets select one accent/material character inside MORA; they are not separate product brands or independent component libraries.

The previous single-palette/no-theme-switching statement describes the original fixed DAK palette and is superseded for the browser shell by the versioned adaptive shell-control contract. The semantic status roles remain fixed: success, warning, danger and information are not repurposed as decorative accent colours.

The control engine is `ecosystem/mora/shell-control.js`. It resolves independent shell layers (theme, responsive layout, density, navigation, windowing, material and motion) in Auto, Hybrid and Manual modes. Hybrid mode supports a per-layer lock. System reduced-motion and reduced-transparency preferences take precedence over visual presets.

The detailed user-facing and native-boundary specification is in `docs/MORA_SHELL_CONTROL.md`; the machine-readable configuration is `schemas/mora-shell-control.v1.schema.json`.

The browser implementation changes only MORA's own presentation. It does not switch the host OS session, control the DAK kernel compositor, install services or alter drivers and hardware. Native shell replacement remains gated by DAK session, compositor, input/display, accessibility and capability services.

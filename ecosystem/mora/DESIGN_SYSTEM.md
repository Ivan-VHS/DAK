# Mora Design System — Imperial Noir & Glass

**Canonical source:** DAKOS / Mora · **Schema:** `mora.theme.v1` · **Maintainer:** Ivan-VHS.

Mora is the shared desktop identity for DuckOS and the Ivan-VHS application family. Its visual language is **Imperial Noir & Glass**: architectural black surfaces, white information, semantic duck-gold light and industrial acrylic.

## Identity and semantic palette

Mora uses one fixed DAKOS palette: black structural surfaces, white content and dak yellow for selection, focus and primary action. The desktop keeps a deep, near-black radial workspace with a restrained vertical fold rhythm; folds use tonal black, graphite, white highlights and yellow edge light. The palette is not user-switchable and the shell does not retain alternate Amber, Dark or Light modes.

The shell uses a black canvas (`#050505`) and structural shell (`#070707`). Surfaces are layered charcoal acrylic; depth comes from restrained translucency, thin edge light, overlapping curves and local highlights. Gold `#FFD700` replaces the former `#FFD400` and acts only as the selection, focus and primary-action colour. Copper and amber tones from the source become low-opacity gold reflections, never additional product accent colours.

The composition remains content-first: dark material structure frames the work area, a narrow glint marks the active plane, and cards/windows retain readable text and predictable boundaries. The browser reference may use CSS backdrop filtering; the Qt host adapter uses translucent native widget surfaces and painted highlights. Neither claims a compositor-level blur effect.

Application identity comes from names, glyphs and labels rather than per-app rainbow colours. Imported media and user content are not recoloured. Status meaning stays semantic: success green, danger red, information blue, warning gold—with labels and icons in addition to colour.

## Semantic palette

| Token | Value | Role |
|---|---|---|
| Canvas | `#050505` | Deep workspace outside the shell |
| Page / shell | `#070707` | Structural desktop surface |
| Surface | `#111315` | Primary panel and window content |
| Elevated | `#1A1C20` | Raised surface and active group |
| Text | `#F5F5F5` | Main copy |
| Secondary | `#D8DADF` | Supporting copy |
| Muted | `#979BA4` | Secondary metadata |
| Brand | `#FFD700` | Selection, focus and primary action |
| Brand hover / focus | `#FFE36A` | Interactive highlight |
| Brand text | `#070707` | Text on gold |
| Border | `#34373D` | Structural edge |
| Selection | `#332A00` | Gold-tinted selected surface |
| Success | `#22C55E` | Positive system status |
| Danger | `#EF4444` | Error or critical state |
| Information | `#3B82F6` | Informational state |
| Warning | `#FFD700` | Warning state |

Normal text and controls target WCAG AA contrast (4.5:1); primary body copy targets 7:1 where practical. Meaning is never communicated through hue alone: status and alert states retain explicit labels, icons and text.

`mora/theme.json` is the canonical, versioned token source. It contains exactly one palette, `dak`. Saved legacy theme preferences are normalized to this profile; the shell has no theme-cycling control.

mora/theme.json is the canonical token source. Each material defines fill, opacity, blur, grain, specular response and border independently.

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

The shell uses neutral graphite for ordinary surfaces and the Duck yellow accent for focus, selection, primary actions and occasional edge light. Yellow-tinted panels are reserved for selected or hovered states; default cards, docks and window chrome remain neutral so application content stays visually dominant.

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

`mora/theme.json` is the canonical token source. Native adapters may expose toolkit-specific names but must preserve semantic roles and contrast. The shell may read local theme assets; it must not fetch CSS or theme data from a remote server at runtime. Browser backdrop filters are progressive enhancement; native Qt panels use translucent fills and painted edge lighting rather than claiming compositor blur.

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

## Reference-derived media and detail composition

The supplied mobile media screen contributes a useful hierarchy to Mora, not a literal player template. Apply the pattern only when the open task contains a real media or preview object:

1. **Context bar:** back/navigation, current item or workspace title, and only the actions that are actually available.
2. **Dominant preview/work surface:** media frame, game preview, desktop workspace or selected application content. The surface must represent a real selected object; do not use cinematic imagery as a decorative substitute for task content.
3. **Transport/progress strip:** show play/pause, seek, elapsed/total time and quality only when the underlying media subsystem exposes those states. For non-media tools, replace this area with task-specific controls or omit it.
4. **Metadata and actions:** title, source/version/state and a small row of labelled actions close to the object they affect.
5. **Related items:** compact rows with thumbnail, title, supporting metadata and a real progress value where available. On narrow screens this list may become the primary scroll column.
6. **Persistent navigation:** a bottom bar is appropriate on touch-first, task-oriented surfaces when it does not duplicate the main navigation. Desktop uses the established rail/dock hierarchy.

Progress is always state-bearing: it must be backed by a real time, byte, task or lifecycle value. A static yellow line is not a loading state. Ratings, view counts, downloads, online state and account details are excluded unless a real provider supplies them.

The material balance follows the reference: black canvas, two restrained charcoal/acrylic levels, a fine neutral border, one gold active-plane glint and crisp white information. Use at most two translucent layers. Keep text, tables, system telemetry and precision controls opaque; backdrop glass is progressive enhancement with a solid fallback. The gold glint is local to the active surface, not a bright outline on every card.



## Mora 2027 visual refresh

**Current implementation profile:** `Mora 2027 · Graphite and Signal Gold`, defined by `design-system/dak-mora-2027.json` and `design-system/dak-mora-2027.css`. This versioned supplement supersedes the older Imperial Noir & Glass material and neon-acrylic treatments for new and migrated Mora shell surfaces; those descriptions remain historical context only.

- Structural chrome is matte graphite and near-black. Information surfaces use white and warm ivory; muted gold marks selection, focus and primary action only. Semantic status colours remain distinct, labelled and low-frequency.
- The desktop composition keeps the upper system/status strip, left launcher/navigation rail, open central workspace, contextual widget column and bottom dock/taskbar. Launcher categories disclose progressively; app identities and registry IDs remain unchanged.
- Native Qt host adapters consume the same C semantic palette as the browser/mobile layer. This keeps semantic colour roles aligned without pretending that CSS styles are a kernel compositor.
- Browser and mobile presentation use local/system typography fallbacks and local style assets. Mobile remains touch-first and offline-capable.
- Twelve original abstract 1920×1080 SVG backgrounds are published in `desktop/wallpapers/wallpapers.v1.json`; none contains a person, character likeness, franchise mark, remote asset or copied fictional glyph system.
- The normal-text contrast floor remains 4.5:1, control contrast 3:1, minimum target 44 px, visible keyboard focus and reduced-motion behavior. Do not communicate status through hue alone.
- Preview, mobile PWA and host-native Qt shell maturity remain distinct from a DAK kernel-owned compositor, display/input service or provider-backed hardware telemetry.

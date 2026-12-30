# IVHS UI 2027 — responsive desktop and shell standard

**Status:** implementation baseline for the Duck desktop shell and Mora desktop surface.  
**Design intent:** modern, calm, precise, readable and platform-adaptive. This is a design direction, not a claim that every operating system or native toolkit has already been verified.

## Visual direction

- Content-first technical editorial layout: a stable navigation rail, clear workspace hierarchy and predictable action placement.
- Functional depth only: restrained surface separation, fine borders and shallow shadows. No neon glow, decorative blur stacks or fake physical controls.
- A single high-attention accent: Solar Yellow. Use it for primary actions, selected navigation, focus and key status—not paragraphs or long labels.
- Clear typography with system-font fallbacks. Use tabular numerals for times, measurements, counters and telemetry.
- Motion is short, purposeful and optional. Respect reduced-motion, high-contrast and forced-colors settings.

## Semantic palette

| Role | Dark | Light |
|---|---|---|
| Page | `#0A0A0A` | `#FCFBF7` |
| Surface | `#141414` | `#FFFFFF` |
| Raised surface | `#1F1F1F` | `#F2F2F0` |
| Primary text | `#FFFFFF` | `#0A0A0A` |
| Secondary text | `#D0D0CB` | `#303030` |
| Muted text | `#A5A5A0` | `#4A4A4A` |
| Border | `#3B3B3A` | `#D4D4D4` |
| Accent | `#FFE600` | `#FFE600` |
| Text on accent | `#080808` | `#080808` |

Never place white text on yellow. Never use yellow as small body text on a light surface. Errors, warnings and success states retain distinct semantic colors and are never encoded by color alone.

## Layout and screen support

| CSS viewport width | Layout behaviour |
|---:|---|
| 320–560 px | Compact single-column workspace, scrollable toolbar and dock, two-column tiles where space allows |
| 561–820 px | Collapsed navigation rail, compact dashboard and full-width content panels |
| 821–1200 px | Narrow navigation rail, simplified top context and responsive content grid |
| 1201–1919 px | Standard desktop composition |
| 1920–3199 px | Expanded workspace, larger content gutters and stable four-column metric layout |
| 3200 px and above | 4K/5K/8K-oriented maximum widths, larger spacing and typography without stretching controls indefinitely |

- 16:9 is a supported composition target, not a hard-coded canvas ratio. The workspace fills the available viewport and reflows when the window is resized.
- Use CSS pixels, `rem`, `clamp()`, `minmax(0, 1fr)`, container-aware minimums and intrinsic content sizing. Do not assume physical panel pixels.
- High-DPI behaviour relies on browser/device-pixel-ratio scaling and OS display scaling. Do not use CSS `zoom` as a substitute for DPI support.
- Use `100dvh` with sensible fallbacks, safe-area insets and scrollable inner panes. Dialogs and app windows must have viewport-bounded max-heights and internal scrolling.
- No fixed-size dashboard card, title or dock item may force horizontal page overflow. Long IDs and filenames must wrap or scroll inside their own bounded region.

## Platform expectations

The web/PWA surfaces use standard CSS, semantic HTML and system-font fallbacks so they can run in current browsers on Windows, macOS and Linux. Native Tk/Win32/Qt surfaces require their own platform adapters and must be tested on each target; a shared palette alone does not establish cross-platform verification.

## Quality gates

- One canonical shared token stylesheet per surface; do not stack competing concept, cinematic, premium and resolution stylesheets.
- Keyboard focus is visible on every interactive control.
- Reduced motion, forced-colors and higher-contrast preferences are respected.
- Selected states have a non-colour cue such as a border, inset rail or icon treatment.
- Toolbars and docks may scroll inside themselves but must not cover primary content.
- At least one smoke pass is required at 1280×720, 1920×1080, 2560×1440 and a 3840-CSS-pixel-wide viewport. Test 8K panels at the OS/browser's logical CSS resolution rather than assuming 7680 CSS pixels.
- A structural stylesheet test is not a substitute for screenshot-based visual QA on the actual browser and operating systems.

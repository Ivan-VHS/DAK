# MORA / BLACKLINE Shell Visual Standard — 2026

## Intent

DAK is the system shell: it helps people orient themselves, open tools, manage workspaces and understand device state. MORA is the desktop visual language; BLACKLINE is the touch-first mobile expression. They share tokens and interaction rules without forcing the same layout onto a mouse/keyboard workspace and a phone.

This standard refines the current desktop and mobile CSS. It does not claim that a browser preview controls the kernel, compositor, radios, host processes or hardware.

## Visual language

- Base: near-black `#050505`; elevated surfaces `#111315` and `#1A1C20`.
- Primary text: `#F5F5F5`; secondary text: `#D8DADF`; quiet metadata: `#A6A9AF`.
- MORA accent: signal yellow `#FFD700`, used for selection, primary actions, active navigation and focused controls.
- Structural border: `#34373D`; stronger accent boundary: `#665600`.
- Success: `#66C58A`; destructive/error: `#FF8179`. Status meaning is independent from product branding; never paint every state yellow.
- Light mode: warm neutral canvas `#F4F3EE`, white surfaces, charcoal text and muted ochre accent. It is a genuine palette, not a simple inversion.

## Desktop composition

1. A compact top bar carries product identity, active context, global search and account/session actions.
2. The left rail is persistent navigation. Labels stay visible at normal desktop widths; compact mode may become an icon rail only when tooltips and accessible names remain available.
3. The main workspace has one clear page title and primary action. Data cards use restrained borders and flat surfaces.
4. The dock is an execution/navigation surface, not a decorative glass sculpture. Selected, running and pinned states must be distinguishable.
5. Dialogs and command surfaces use opaque, readable layers. Avoid blur-heavy backdrops and ambient glow behind dense information.

## Mobile composition

- The screen is touch-first and edge-to-edge, respects safe-area insets and keeps primary navigation reachable.
- App tiles have stable icon dimensions and labels; color variation is not used as the sole way to distinguish applications.
- Quick controls and sheets use at least 44 CSS px interaction targets where practical.
- One-hand mode, accessibility controls and reduced motion remain explicit preferences.
- The bottom navigation stays visually separate from scrollable content and does not obscure the final item.

## Responsive behavior

- Reflow content; do not scale a desktop grid down until labels and hit areas become unusable.
- Desktop compact mode may collapse the left rail; mobile uses a distinct bottom-navigation model.
- At narrow widths, keep search and primary actions available before secondary telemetry or decorative content.
- Test at 1440, 1280, 1024, 820, 560 and 390 CSS px, including 200% OS scaling and safe-area devices.

## Motion and performance

- Use brief state feedback, not continuous animation. Respect `prefers-reduced-motion` and the persisted reduce-motion preference.
- Avoid permanent blur, shimmer, parallax, animated wallpaper and repeated large shadows.
- Power-saver mode removes nonessential effects. A visual transition must never delay an operation.

## Truthful system state

The desktop and mobile preview may show sample values only when clearly labelled as demo data. A PWA or host shell must not imply that it has kernel, compositor, hardware, network or process privileges it does not possess. Show unavailable state plainly until a real service adapter exists.

## Acceptance gate

- Every action has hover, focus, pressed, disabled and selected states as relevant.
- Keyboard focus remains visible and is not communicated by color alone.
- Body and metadata text remain readable on their actual surfaces; status colors are semantically distinct.
- Desktop layout remains usable with a narrow content pane; mobile layout remains usable with 320 px width and safe-area insets.
- CSS remains self-contained: system font stacks are preferred over remote font imports.
- Existing app IDs, data attributes, command-palette hooks, PWA caching and local preference contracts are unchanged.


## Native MORA desktop

The native Qt desktop follows the same MORA tokens as the browser preview: near-black canvas, quiet raised surfaces, white text and signal-yellow focus / primary actions. The application catalog keeps its adaptive column count and launch semantics. Search and category filtering are visually grouped; the dock is a separate surface; card states retain their true meanings (\`NATIVE\`, \`READY\`, \`NOT PORTED\`). Continuum telemetry remains exactly as supplied by the state provider, and unavailable processor readings remain unavailable rather than being represented as synthetic metrics.

The native shell uses the Qt widget toolkit directly. This refinement changes object names, QSS, spacing, focus feedback and surface composition only; it does not alter the window lifecycle, process launcher, catalog source, shared state ABI, or kernel/compositor responsibilities.

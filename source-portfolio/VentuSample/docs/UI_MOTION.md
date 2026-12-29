# VentuSample UI motion contract

VentuSample implements the AETHER-ANAS white/blue/red motion system with native Qt animations, extended by the shared Anatidae / Pond Motion profile. Movement is state feedback, never ambient decoration. Duck, feather and water motifs remain optional showcase material, never permanent chrome behind audio controls. The 2026 Motion Lab concepts are adapted to Qt Widgets; the browser-only mesh, CSS blur and pointer-driven portal layers are not introduced into the audio workstation.

## Timing and physics

- Controller acknowledgement: 0–40 ms; never delay the action.
- Hover/focus/state: 80–140 ms.
- Pane and graph changes: 160–240 ms.
- Scene/preset transitions: 260–380 ms.
- Reduce Motion and Eco mode: retained fades are capped at 80 ms; spatial movement is omitted.

Default easing is `cubic-bezier(0.2, 0.8, 0.2, 1)` (Qt OutCubic). Normal and Expressive modes use a bounded mass-spring-damper solver on the UI thread: semi-implicit integration, a maximum 32 ms frame delta and two substeps. Expressive Motion uses a stronger response and a 1.35x duration multiplier, capped at 380 ms. Reduced/Eco fades remain bounded at 80 ms and take precedence over Expressive.

## Colour semantics and surfaces

- `#0039A6` / `#0B1F3A`: navigation, focus and calm signal state.
- `#D52B1E` / `#B51A10`: generation, mutation, clipping and safety events.
- Clear native cards, restrained edge highlights and selected-tab feedback carry the Liquid Glass reference without sacrificing readable parameter surfaces.
- No large-area flashing, uncontrolled parallax, mouse magnets or decorative rainbow gradients.

## Settings and tempo

The View → Motion Settings dialog persists Reduce Motion, Eco / Low-CPU Visuals, Expressive Motion and Sync to BPM. VentuSample's internal project BPM drives a restrained beat indicator; this is project-tempo feedback, not an external DAW transport connection. Reduce Motion and Eco mode suspend the beat indicator and cap retained transitions at 80 ms.

Qt animations, spring timers and the beat timer run on the UI thread only. They do not run inside DSP callbacks, audio buffers, generator workers or stochastic-routing code.

## Spring solver parameters

| Mode | Stiffness (k) | Damping (c) | Mass (m) | Duration scale |
| --- | ---: | ---: | ---: | ---: |
| Normal | 240 | 22 | 1.00 | 1.00x |
| Expressive | 340 | 20 | 0.85 | 1.35x |
| Reduced / Eco | no spatial spring | no spatial spring | — | maximum 80 ms |

The solver uses semi-implicit Euler integration with two substeps per timer tick and clamps the frame delta to 32 ms. Its timer is parented to the animated widget, runs on the Qt UI thread, and is stopped when a newer spring replaces it or the widget is destroyed. Existing graphics effects owned by other UI subsystems are never replaced.

Blue is the standard action and focus language; red is reserved for critical states. See [UI_UX_2026_CONVERGENCE.md](UI_UX_2026_CONVERGENCE.md) for canonical light/dark tokens and accessibility targets.


## Motion Constitution v2026 mapping

The shared token, accessibility and documentation source is [Motion Constitution v2026](MOTION_CONSTITUTION_V2026.md). This native contract remains the authority for what this application actually ships.

- Canonical easing names: `--ease-spring` (bounded paddle response) and `--ease-snappy` (predictable state transitions); native curves are mapped in this document.
- Canonical scale envelope: `--motion-scale` = 0.4×–2.2× and spring stiffness multiplier 0.7–1.4. These are shared design tokens; they are not exposed as user controls unless the application UI and runtime explicitly implement them.
- Reduced Motion: OS preference and `UI_REDUCED_MOTION` take precedence; spatial/ambient motion is removed, state changes remain immediate, and only essential feedback may retain a fade of up to 80 ms.
- Theme/layout parity: light/dark themes, keyboard focus and high-DPI layouts remain required. 2×2 overview and focus-scene are showcase layout targets, not a claim that this native product already provides those views.
- Telemetry graphics: SVG/Canvas/native-paint charts must bind to sourced model values, show units and an accessible textual equivalent, and expose stale/error/unknown states. Demo data must be labelled.

### Product-specific maturity

VentuSample has native Qt motion settings, bounded spring/property transitions and an optional project-BPM beat indicator. Its generator and DSP path are offline; there is no external DAW transport or real-time mixer. Any waveform/meter must be based on an actual preview/render buffer and must not run inside DSP callbacks or generator workers.


## Mora Drapery Motion

The VentuSample masthead carries a 52 px amber cloth strip beneath the product identity. Its gradient, irregular fold spacing, shaded valleys and narrow gold highlights establish a heavy woven fabric rather than a repeating flat stripe. A bounded Qt UI-thread timer advances a very small phase offset; Normal uses a 1.35 px displacement and Expressive uses 2.5 px.

Reduce Motion, Eco Visuals and the `UI_REDUCED_MOTION` process override stop the timer and retain a static cloth surface. The banner lives outside the generator tabs and is not rendered in audio buffers, worker threads, DSP callbacks or waveform data. Theme, tempo and audio rendering remain independent from the decorative material.

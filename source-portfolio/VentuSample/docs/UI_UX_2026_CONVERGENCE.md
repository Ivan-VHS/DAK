# UI/UX 2026 — VentuSample convergence

**Product:** VentuSample · **Shell:** Qt 6 Widgets · **Visual system:** Mora Revival

VentuSample is an operational audio workstation. The interface should feel modern, powerful and tactile while keeping the generator sequence and numeric parameters immediately understandable. Graphite is the dark work surface, warm paper is the optional light surface, gold is the primary action, and copper/walnut texture is limited to the decorative banner.

## Semantic palette

| Token | Dark | Warm light | Role |
|---|---|---|---|
| bg | #050505 | #F7F1E6 | Workspace |
| surface | #101010 | #FFFDF8 | Panels / editors |
| ink | #FFFFFF | #2B2118 | Primary text |
| secondary | #E5E5E5 | #514334 | Supporting text |
| muted | #A6A6A6 | #6D5E4E | Metadata |
| accent | #FFD700 | #805400 | Primary action |
| accent hover | #FFE6A3 | #966B24 | Hover |
| signal | #FF7777 | #A63D36 | Semantic signal |
| selection | #2B2200 | #F2E6D1 | Selected content |

Do not recolor waveform data, meters, plugin artwork, sample content or exported audio to match shell tokens.

## Hierarchy and density

- Follow sound identity → structure → groove/texture → master → optional source → export.
- Keep the generator scrollable. Separate files/results and logs from parameter controls.
- Use a 4 px base spacing rhythm and 4/8/12/16/24/32/48 px scale.
- Prefer 44 px action targets and 44 px fields where Qt controls allow; keep accessible names and explicit units on sliders and parameter controls.
- Show busy, complete and error states in text as well as visual styling. Prevent duplicate render actions.

## Accessibility and motion

Maintain keyboard traversal, visible focus, native text scaling and device-independent sizing. Target 4.5:1 normal-text contrast, 3:1 focus contrast and 7:1 primary copy where practical. Reduced Motion and Eco suspend the beat indicator and override Expressive Motion. Supported GUI transitions remain bounded by 80–140 ms feedback, 160–240 ms pane changes and 260–380 ms context changes.

## Product-specific boundaries

| Event | Timing |
|---|---:|
| Direct acknowledgement | 0–40 ms |
| Hover/focus/state | 80–140 ms |
| Pane transition | 160–240 ms |
| Context transition | 260–380 ms |
| Reduced-motion replacement | ≤80 ms |

Expressive Motion may scale supported transitions by 1.35×, capped at 380 ms. Reduced Motion removes spatial movement and caps retained fades at 80 ms; Eco follows the same conservative path. Animations and beat indicators run on the GUI thread, never in DSP callbacks, audio buffers or generator workers. BPM indication is driven by the current project tempo, not an external DAW transport.

## Responsive and high-DPI

Use Qt device-independent sizing and reflow/scroll instead of hiding fields. Validate narrow/wide windows, keyboard-only operation and 100%, 125%, 150% and 200% scaling. Manual display review remains pending until performed.

## Product-specific implementation

VentuSample is a Qt 6 audio-pack workstation. Keep the generator workflow and scrollable form; use project BPM only for the existing restrained beat indicator; keep progress/status separate from logs and results. Give controls accessible names and explicit units. Qt motion remains on the GUI thread and never enters DSP callbacks, audio buffers or generator workers.

## Engineering references

- [Qt 6 Accessibility](https://doc.qt.io/qt-6/accessible.html) · [Qt 6 High DPI](https://doc.qt.io/qt-6/highdpi.html)
- [WCAG 2.2 Focus Appearance](https://www.w3.org/WAI/WCAG22/Understanding/focus-appearance.html)
- [Microsoft Windows app design](https://learn.microsoft.com/windows/apps/design/)

These are targets; this page does not claim manual acceptance checks have already passed.


## VentuSample brand-preserving adoption

The dark workbench base is `#050505` / `#101010` with neutral white/grey content.
Purple remains the product action color, magenta is reserved for audio-domain
signals, and mint is used for keyboard focus. Do not recolor waveform data,
meters, plugin artwork or sample content to match shell tokens.

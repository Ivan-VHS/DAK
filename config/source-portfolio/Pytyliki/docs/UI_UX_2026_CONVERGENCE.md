# UI/UX 2026 — shared product interface contract

**Maintainer:** Ivan-VHS · **Product:** Pytyliki  
**Design language:** Imperial Noir — black / white / yellow with audio-derived tonal roles, adapted to native Win32 controls.

This is an implementation contract for an operational desktop tool, not a marketing dashboard. The next useful task should be obvious; information should remain legible; visual polish must never interfere with processing, diagnostics or file operations.

## Semantic palette

| Token | Value | Role |
|---|---|---|
| page | #070707 | Stable tonic foundation |
| surface | #111315 | Main work surface and logs |
| elevated | #1A1C20 | Secondary panels |
| fg | #FFFFFF | Primary text |
| secondary | #E5E5E5 | Supporting content |
| muted | #A6A6A6 | Hints and metadata |
| brand | #FFD400 | Perfect-fifth action signal |
| brand_hover | #FFE45C | Hover emphasis |
| on_brand | #070707 | Text on gold actions |
| selection | #332A00 | Selected content |
| danger | #FF6B72 | Critical/destructive status |
| success | #2EAD68 | Successful operation |
| info | #6CA8FF | Informational status |

The native Win32 implementation uses the same semantic palette. Status meaning
remains explicit in text and icons; tonal colour never replaces severity or
hardware evidence.

## Audio-derived tonal roles

The supplied recordings point to C natural minor in the first version and a
G-minor centre with mixed passages in the second. The role mapping is
transposable: C/G are tonic anchors, Eb/Bb are the minor-third support layer,
and G/D are perfect-fifth action anchors. The shell stays neutral; yellow is
reserved for the dominant action/focus role and white carries primary content.

The shared reference is [Reaper's native tonal UI contract](https://github.com/Ivan-VHS/Reaper/blob/main/docs/UI_UX_2026_CONVERGENCE.md).
Do not put beat-driven animation into the C11 processing, benchmark, FFI or
worker paths. Existing Reduced Motion and Eco limits remain authoritative.

## Hierarchy and density

- Task-first workflow: primary operation first, supporting context second, logs and diagnostics in separate reachable panes.
- Use an 8 px spacing rhythm. Keep labels, values and units visible.
- Prefer 40–44 px action targets and 38–44 px inputs where native controls allow it. Dense tables may use 34–36 px rows when readable.
- Use native system typography for controls and monospace text for logs, hashes and numeric diagnostics.
- Never communicate success, failure or risk through color alone.

## Accessibility and input

- Give interactive controls meaningful accessible names and visible keyboard focus.
- Preserve native keyboard navigation, shortcuts, selection behavior, text scaling and high-DPI handling.
- Target 4.5:1 contrast for normal text, 3:1 for large text/focus, and 7:1 for primary body text where practical.
- Reduced Motion overrides Expressive Motion. Eco suppresses nonessential transitions.
- Respect OS accessibility preferences and `UI_REDUCED_MOTION`; hover, color or motion must never be the only cue.

## Motion 2026

| Event | Timing |
|---|---:|
| Direct acknowledgement | 0–40 ms |
| Hover/focus/state | 80–140 ms |
| Pane/graph transition | 160–240 ms |
| Context transition | 260–380 ms |
| Reduced-motion replacement | ≤80 ms |

Motion is functional feedback, not ambient decoration. Expressive Motion may scale supported transitions by 1.35×, capped at 380 ms. Reduced Motion removes spatial movement and caps retained fades at 80 ms; Eco follows the same conservative path. OS preferences and `UI_REDUCED_MOTION` take precedence.

Animation stays outside processor benchmarks, C11 workers, FFI and DSP paths. Cancel transitions when their owner is destroyed. Do not invent BPM/transport sync without a real tempo source.

## Responsive and high-DPI

Reflow panels instead of compressing labels or hiding actions. Test narrow/wide windows, keyboard-only use, and 100%, 125%, 150% and 200% scaling. Manual monitor review remains an acceptance item until performed.

## Product-specific implementation

Native Win32 processor workstation: retain responsive control layout, owner-drawn feedback, DPI awareness, persisted Normal / Expressive / Reduced / Eco preferences and registry compatibility. Do not add browser-only blur/parallax or motion to precision controls. Keep visuals separate from C11 processor, FFI, benchmarks and DSP execution. The GUI remains Windows-only.

## Engineering references

- [Qt Accessibility](https://doc.qt.io/qt-6/accessible.html) · [Qt High DPI](https://doc.qt.io/qt-6/highdpi.html)
- [WCAG 2.2 Focus Appearance](https://www.w3.org/WAI/WCAG22/Understanding/focus-appearance.html)
- [Microsoft Windows app design](https://learn.microsoft.com/windows/apps/design/)

References define targets; this document does not claim all manual tests have passed.

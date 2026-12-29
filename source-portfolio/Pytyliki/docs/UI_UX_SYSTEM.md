# UI/UX system

| Area | Contract |
|---|---|
| Product | processor workstation; task-first, not marketing dashboard |
| Layout | distinct CPU, tests, source, DSP and Embedded C groups |
| Theme | light/dark semantic tokens; visible focus |
| Surface | opaque work areas for logs and numeric output |
| Input | keyboard-native controls, explicit action labels |
| Platform | native Win32 GUI; portable C11 core/CLI |

No color-only status signals. GUI claims remain Windows-only unless a separate platform adapter is implemented and tested.

## UI/UX 2026 convergence

See [UI_UX_2026_CONVERGENCE.md](UI_UX_2026_CONVERGENCE.md) for shared semantic tokens, accessibility, responsive behavior and motion budgets. Native Win32 and product-specific constraints above remain authoritative.


## Technical Atlas adapter

The shared [Ivan-VHS Technical Atlas Visual System](https://github.com/Ivan-VHS/DAK/blob/main/docs/TECHNICAL_ATLAS_VISUAL_SYSTEM_V1.md) supplies the grid, type, semantic states and light/dark color roles. Pytyliki keeps its processor-workstation hierarchy and opaque numeric/log surfaces; the new palette is presentation-only. The existing live Win32 screenshot workflow remains the source of README captures.

# Native Shell UX 2027 — NEXT-10

## Outcome
Use standard Slint controls for the active OPlague device workbench so navigation and primary actions are keyboard-operable and responsive, while preserving its read-only inventory and device/driver capability boundary.

## Known / Inferred / Unknown
- **Known:** `apps/desktop/build.rs` compiles `apps/desktop/ui/app.slint`; the desktop uses Slint 1.19; the affected custom controls used Rectangle + TouchArea.
- **Inferred:** Standard `Button` inherits platform keyboard focus and activation and provides a consistent native accessibility path.
- **Unknown:** The exact style and accessibility behavior still need compilation/runtime checks on the supported platform matrix.

## Ten stages

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Trace the active Slint build input | Avoid editing mock or unused UI files | build.rs and desktop Cargo manifest identify app.slint | Keep changes in compiled source | High | Complete |
| 2 | Confirm read-only device/driver contract | Prevent accidental privilege or mutation affordances | Existing app actions and core APIs inspected | No device writes or driver loading | High | Complete |
| 3 | Replace custom touch-only NavButton | Need Tab/Enter/Space support | NavButton inherits std-widgets Button | Validate Slint 1.19 API | High | Implemented |
| 4 | Replace custom PrimaryAction | Standardize the primary command | PrimaryAction inherits Button and exposes clicked | Ensure callback forwarding preserves action route | High | Implemented |
| 5 | Retain active-state and primary affordance | Keep visual hierarchy | Active navigation sets primary style role | Verify style in actual renderer | Medium | Implemented |
| 6 | Add adaptive preferred and minimum window geometry | Remove fixed screenshot-like sizing | Preferred dimensions and minimum geometry present | Ensure content reflows at smaller sizes | Medium | Implemented |
| 7 | Compile Slint and Rust desktop target | Catch DSL/compiler incompatibilities | CI Cargo build result | Requires Slint build tooling | High | Ready for CI |
| 8 | Exercise keyboard focus and activation | Confirm actual user interaction | Runtime keyboard smoke test | Needs display/automation runner | Medium | Pending |
| 9 | Check narrow-window and screen-reader behavior | Verify responsive and accessible behavior | Supported-host manual review | API/runtime support may vary | Medium | Pending |
| 10 | Resolve review and CI findings | Delivery gate | Green build and resolved review | Keep read-only contract intact | Medium | Pending |

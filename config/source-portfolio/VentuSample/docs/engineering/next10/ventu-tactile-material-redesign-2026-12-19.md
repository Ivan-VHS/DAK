# NEXT-10 — VentuSample tactile material redesign
Date: 2026-12-19
Branch: design/ventusample-physical-materials-2026-12-19

## Known / Inferred / Unknown
- Known: current main uses Qt 6 Widgets and the product-owned Lobster Noir palette.
- Known: current panels are plain QGroupBox widgets; parameter strips are QSlider widgets; primary actions are QPushButton widgets; toggles are QCheckBox widgets.
- Known: the requested scope is a real material-feel redesign, not merely a new color theme.
- Known: VentuSample remains a local deterministic offline renderer. UI materials must not invent tape transport, live audio hardware, recording or real-time DAW capabilities.
- Inferred: custom QPainter widgets can give consistent physical surfaces without image textures, network assets or a GPU dependency.
- Unknown: Qt 6 desktop toolchain is not installed in this execution environment; Windows/Linux CI will be the native compile authority.

## Ten-stage rolling horizon
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect current main and UI ownership | AGENTS, workstream map, continuity rules, Qt source and CMake reviewed | Concurrent ecosystem commits may supersede old design branch | High | Verified |
| 2 | Define the material metaphor | Powder-coated chassis, brushed metal panels, rubber switch caps, recessed fader wells and glass-like lamps; palette remains Lobster Noir | Avoid a generic neumorphic gradient-only treatment | High | Verified |
| 3 | Implement reusable painted surfaces | MaterialChassis, MaterialGroupBox, MaterialButton, MaterialSlider and MaterialToggle added; cached deterministic texture tile and bounded QPainter geometry | Native Qt compile pending because Qt 6 is unavailable locally | High | Implemented / CI pending |
| 4 | Integrate native controls | MainWindow factories now instantiate material subclasses; 12 action buttons, 12 switches, 2 sliders and both section groupbox paths were migrated | Mouse hit geometry and keyboard activation require native CI/render test | High | Implemented / CI pending |
| 5 | Apply materials to primary workstation | Powder-coated chassis, rubber bumpers, screw-fastened brushed panels, raised buttons, recessed faders, domed switches and glass readouts are wired; secondary QSS surfaces also use bevels | Native visual screenshot still needed | Medium | Implemented / screenshot pending |
| 6 | Add widget behavior/render test | tests/test_material_widgets.cpp covers click, toggle, slider value and non-flat rendering; ventusample-material-widgets registered in CTest | Execution pending Qt-enabled CI | High | Implemented / CI pending |
| 7 | Document actual material system | PHYSICAL_MATERIAL_SYSTEM_V2.md added and indexed in docs/README.md; unsupported audio editor/tape/VU/patch features explicitly deferred | Documentation checks pending CI | High | Implemented |
| 8 | Build desktop and test suite | PR #488 triggers Windows/Linux Qt desktop builds and CTest; local environment has no Qt6Widgets | Current PR checks are queued/pending | Medium | In progress / CI pending |
| 9 | Inspect screenshot and refine material depth | Build and capture VentuSample CI job is queued; no native runtime image has yet been captured | Use CI screenshot if emitted; otherwise keep verification limitation explicit | Medium | Blocked by CI |
| 10 | Replace stale theme PR with current-main review | PR #488 opened from current main; superseded PR #484 closed; new PR reports native CI as pending | Do not merge before all required checks pass | High | In progress |

## Scope boundary
Presentation-only. Keep audio engine, DSP algorithms, deterministic seeds, preset serialization, worker scheduling, MIDI/WAV contracts and offline-only capability boundary unchanged.


## Implementation update — 2026-12-19
- Review PR: https://github.com/Ivan-VHS/VentuSample/pull/488 (open; not merged).
- The superseded gradient-only PR #484 was closed and points to #488.
- Changed native UI surface paths: src/material_widgets.hpp/.cpp, src/mainwindow.cpp, CMakeLists.txt, tests/test_material_widgets.cpp, docs/uiux/PHYSICAL_MATERIAL_SYSTEM_V2.md, docs/README.md and this forecast.
- Material paint is deterministic and cached; no external texture files, GPU-only rendering or audio-engine changes were introduced.
- Local verification limit: Qt6Widgets is unavailable in the execution container. The current source has not been compiled locally; Windows/Linux Qt builds and the offscreen material-render test are pending in PR CI.
- Current visual truth: this is a real custom-painted Qt implementation in source, not just a static image. A native application screenshot is not yet available.


## Follow-up hardening — 2026-12-19
- The material palette is now propagated to dynamically opened plugin and motion-settings dialogs, not only to the initial main-window descendants. This prevents Lobster Noir material colors from appearing inside dialogs while a different saved theme is selected.
- Horizontal and vertical faders now use Qt's `QStyleOptionSlider::upsideDown` to follow the real native direction, including RTL and inverted settings.
- Qt painting types are explicitly included in the implementation source to reduce dependence on transitive headers.
- Latest branch head at this update: 8b58b2c3bfe12f8eee2f7c622559eaade4cac5bc. PR #488 is open, mergeable=true, merged=false.
- Latest GitHub workflow snapshot for that head: screenshot build, Windows 11 native Qt desktop build and Linux DSP + Qt desktop build are queued/pending. The authoring container still lacks Qt6Widgets; native compile and the Qt render test have not been locally verified.

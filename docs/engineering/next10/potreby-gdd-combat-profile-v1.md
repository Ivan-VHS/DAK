# NEXT-10 — Potreby GDD Combat Compatibility Profile v1

**Repository:** Ivan-VHS/DAK  
**Target branch:** feat/potreby-canonical-game  
**Existing pull request:** [DAK #659 — Potreby canonical live tactical combat](https://github.com/Ivan-VHS/DAK/pull/659)  
**Source:** Potreby_Full_GDD_66_Sheets-v2.xlsx (66 worksheets)  
**Goal:** implement the executable P/K/G combat subset from the attached GDD as a bounded C17 compatibility profile without replacing the active 0.6.0 host rules, approved roster, arenas, or rendering path.

## Known / Inferred / Unknown

**Known**
- The attached workbook contains 66 sheets. Sheets 05–15 define the three actions, static warning, clash/priority rules, parry, combo-derived mobility, eight/ten-cell queues, ten-round limit, damage and counter rules.
- The active Potreby 0.6.0 branch already contains 15 approved fighters, nine arenas, and an eight-cell Attack / Maneuver / Mobile Guard host loop.
- The current native C++20 host and standalone Reaper 60 Hz ruleset are separate execution paths; a versioned authority adapter is not yet connected.

**Inferred / explicit implementation choices**
- This new module is a compatibility simulation and testable source-of-truth for the P/K/G workbook subset, not a replacement authoritative host runtime.
- P maps to a fast/hand attack candidate, K to a heavy/kick candidate, G to mobile guard. Combo mobility is derived from action history, not exposed as a fourth button.
- The 96-unit close-range cutoff for the P priority bonus, integer floor rounding, and interpreting “ignore the next static warning” as a fourth identical action are implementation defaults documented in the module.

**Unknown**
- Target-device 60 FPS qualification, measured frame-time distribution, GPU backend/asset streaming, full 22-tech procedural animation stack, production sprite sheets, online PvP/rollback transport and host audio integration remain unverified.

## Ten-stage rolling forecast

| # | Stage / outcome | Acceptance gate | Dependency / risk | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect workbook combat chapters and current Potreby ownership | Exact source sheets and active branch files reviewed; preserve canonical fighter/arena data | Existing runtime rules differ from workbook actions | High | Verified |
| 2 | Define versioned C17 P/K/G ABI and bounded state | Public header, explicit enums, caller-owned records, input/state validation | ABI drift; keep profile namespaced under gdd-core | High | Complete |
| 3 | Implement deterministic cell resolver | Guard, priority, clash, parry, static warning, guard break, damage and round adjudication | No heap allocation; integer-only arithmetic | High | Complete |
| 4 | Implement derived mobility | G→P/K dodge, K→G→P side roll, P→K→K high jump, clash→G rebound | Pattern precedence and slot transitions | High | Complete |
| 5 | Add regression suite | Queue bounds, guard, warning/guard-break, parry, damage/fatigue, counter, mobility and 10-round tests | Test edge cases, no flaky timing | High | Complete |
| 6 | Integrate a dedicated CMake target and sanitizer CI | Standalone GCC/Clang sanitizer build and CTest pass; repository workflow runs same checks | Full DAK CI still needs to execute on the PR head | High | Local pass; CI pending |
| 7 | Trace workbook rules and compatibility mapping | Source map identifies exact sheet ranges and non-authoritative boundary | Do not let GDD overwrite existing 15 fighters/9 arenas | High | Complete |
| 8 | Port selected profile rules into the active Reaper authority path | Versioned Reaper API and conformance tests with explicit runtime authority | Requires separate adapter design and review | Medium | Planned |
| 9 | Implement/qualify visual and procedural animation requirements | Renderer uses authored assets, regression captures and per-frame timing evidence | GPU/assets/target devices not available in this increment | Low | Planned |
| 10 | Release and balance qualification | Full CI green, deterministic replay evidence, match simulation and hardware timing report | Balance data and target machines required | Medium | Planned |

## Current execution record

- Added projects/potreby/gdd-core/ with C17 library, public header, JSON profile and CTest suite.
- The tests cover standard/extended queue validation, full guard, perfect parry, static warning, guard break, flow reset, clash/critical clash, combo mobility, damage/finisher/fatigue, counter slot skip, idle warning, match end at round 10 and invalid-call transactional behavior.
- Local verification: GCC 14.2 Debug + ASan/UBSan build and CTest passed; Clang 17 Debug + ASan/UBSan build and CTest passed; JSON syntax validation passed.
- GitHub Actions status must be read from the exact updated PR head. Local tests are not evidence of green remote CI.
- Existing active host runtime, fighter IDs, art approval, nine arenas and rendering responsibilities remain unchanged.

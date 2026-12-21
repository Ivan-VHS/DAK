# NEXT-10 — Ivan-VHS native desktop shell v1

**Repository:** Ivan-VHS/DAK  
**Branch:** feat/ivan-vhs-native-desktop-shell-v1  
**Status:** implementation staged; native build and CI verification pending.

## Outcome

Refine the existing Qt 6 native Mora desktop into a composed workspace screen inspired by the supplied reference's information hierarchy, while preserving DAK's app catalogue and native-launch boundaries. Add a portable C11 timing policy so motion is bounded and can be disabled or shortened for accessibility and low-CPU modes.

## Ten-stage horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect current shell, catalog, native launch, task policy and CI | Source and contracts reviewed before editing | None identified | High | Verified |
| 2 | Define composition and motion boundary | Keep live catalog counts; no invented activity or telemetry; animation stays presentation-only | Avoid changing app IDs and launcher behavior | High | Verified |
| 3 | Add C11 motion contract | API bounds standard transitions at 380 ms and Reduced/Eco at 80 ms | Unknown flags must not weaken bounds | High | Implemented |
| 4 | Add native workspace overview | Qt window shows actual app/module/launcher counts and preserves search/filter/grid | Small displays may need layout review | High | Implemented |
| 5 | Apply restrained native entrance transition | Uses window opacity and OutCubic; environment/QSettings Reduced/Eco override caps at 80 ms | Some compositors may ignore top-level opacity | Medium | Implemented |
| 6 | Add deterministic C regression cases | Covers zero, normal, capped, Reduced, Eco, combined and unknown flags | Compiler not yet run | High | Added; pending |
| 7 | Integrate C and C++ targets in CMake | Desktop and tests link the same C11 policy target | Full Qt/CMake graph not available locally | High | Implemented; pending build |
| 8 | Run native desktop tests and smoke path | Linux Qt6 CI build, CTest and catalog validation pass | CI result not yet available | Medium | Pending |
| 9 | Review responsive and accessibility behavior | Check 200% scaling, focus paths, reduced motion and 960×640 minimum window | Requires real GUI display review | Medium | Pending |
| 10 | Merge only after required review and checks | Human review, protected branch policy and green PR checks | No auto-merge or bypass requested | High | Pending |

## Known / Inferred / Unknown

**Known:** The repository already contains a Qt6/C++20 native desktop, live application catalogue, search/category filters, native launcher, keyboard shortcuts, Continuum context refresh and offscreen smoke test.

**Inferred:** A dashboard hero and live catalogue counts provide the clearest native adaptation of the supplied reference without borrowing its personal financial data or inventing unrelated financial functionality.

**Unknown:** The visual result on actual Windows/Linux displays, top-level opacity support on each compositor, and the outcome of the complete repository CI run.

## Verification record

No full Qt build, GUI screenshot review or CTest run has been claimed in this task record yet. The added C11 policy test is intended to run as `native-desktop-motion-policy`; the existing native desktop workflow should build it because it is registered in the desktop CMake project.

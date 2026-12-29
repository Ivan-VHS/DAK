# NEXT-10: bounded collective swarm model v1

**Repository:** Ivan-VHS/Pytyliki  
**Primary workstream:** Hardware & Native Engineering  
**Status:** implementation branch prepared; full repository CI pending  
**Branch:** feat/fly-swarm-simulation-v1

## Known / Inferred / Unknown

- **Known:** the supplied research note describes local separation, alignment and cohesion rules, optional attractors and flow/environment influences, and distinguishes biological behavior from engineering models.
- **Known:** Pytyliki owns bounded native mechanisms; the existing robotics surface uses the Reaper contract with a C11 native host. Physical hardware effects default to denied.
- **Inferred:** a bounded deterministic 2D boids model is the smallest useful executable interpretation of the source. A toroidal world is a convenient simulation boundary, not a claim about natural fly swarms.
- **Unknown:** biological parameter calibration, species-specific behavior, 3D aerodynamics, sensor noise and real-world validation are outside the supplied evidence and this task.

## Rolling stages

| # | Outcome / acceptance gate | Dependency and risk | Confidence | Status |
|---|---|---|---|---|
| 1 | Confirm repository owner, robotics boundary and existing contracts | Read AGENTS.md, workstream map, robotics source and CI; avoid a domain-incorrect cross-repo copy | High | Verified |
| 2 | Define a bounded simulation contract and explicit non-goals | Keep biological claims and physical deployment outside the API | High | Verified |
| 3 | Implement fixed-size C11 state/API and deterministic 2D stepping | Reuse pl_robotics_status; ensure no I/O, heap allocation or hardware effects | High | Verified |
| 4 | Cover edge cases: duplicate IDs, overlap, finite values, speed and time-step bounds | Numerical overflow and exact-position collisions | High | Verified |
| 5 | Add regression tests for all three rules, external fields, wrapping and replay | Tests must remain active in Release builds | High | Verified |
| 6 | Integrate the robotics sources and test targets into CMake | Existing robotics workflow referenced targets that were absent from the inspected CMake file; integration must reconcile them | Medium | Implemented; CI pending |
| 7 | Extend the focused robotics workflow to build and run both existing and swarm tests | GitHub Actions runtime is the authoritative full-build check | Medium | Implemented; CI pending |
| 8 | Record API limits, evidence boundary and reproducible test commands | Avoid presenting a generic model as a fly-physics model | High | Verified |
| 9 | Review branch diff, file inventory, CMake target wiring and task manifest | Verify all paths and ensure only relevant files changed | High | Ready |
| 10 | Read GitHub Actions results and reconcile any failures before merge | Full repo build, Windows/Linux portability and branch protection are not locally reproducible here | Medium | Pending |

## Evidence available now

- Local standalone GCC build of robotics_swarm.c and test_robotics_swarm.c with -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror: **passed**.
- Local test output: PYTYLIKI_ROBOTICS_SWARM:PASS.
- Full CMake build and GitHub Actions: **not yet run** in this environment.
- The task branch and pull request are delivery vehicles; they do not imply merge or production readiness.

## Rollback

Revert the focused task commits or close the pull request. No existing ABI is changed; the new API is additive.

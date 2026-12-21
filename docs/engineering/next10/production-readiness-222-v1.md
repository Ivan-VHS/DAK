# NEXT-10 — 222-point production-readiness gate

**Repository:** Ivan-VHS/DAK  
**Task:** `production-readiness-222-v1`  
**Outcome:** a bounded, host-side checker for the supplied 222-item OS/application readiness checklist, plus a Reaper policy gate and reproducible tests.

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk and contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Reconnaissance and ownership | Required by AGENTS, NEXT-10 and language profile | DAK README, AGENTS, language profile, CMake and current Reaper policy inspected | If ownership overlaps, keep this host-only under DAK | High | Verified |
| 2 | Define catalog and ledger contract | Depends on source checklist and target profiles | 222 sequential IDs; OS/APP/BOTH preserved; shared scope has per-profile evidence | Do not infer a pass from missing evidence | High | Verified |
| 3 | Implement bounded C11 parser and evaluator | Native implementation anchor required for executable source changes | Strict field/length/count/scope/status validation and profile-isolated counts; four focused tests pass | Reject malformed or duplicate records | High | Verified |
| 4 | Implement Reaper policy decision | Reaper is canonical for DAK policy and orchestration | Policy and regression source added; full Reaper interpreter execution is registered for CI but not run locally | Keep policy-only claim explicit | High | Implemented / CI pending |
| 5 | Add 222-item source catalog and evidence template | Needed by the host CLI and human workflow | CLI validates all 222 ordered rows across 13 sections | UTF-8 and tab-delimited source must remain stable | High | Verified |
| 6 | Integrate with native build | Reuse current CMake/Make boundaries | Root CMake subdirectory and `native/Makefile` readiness targets added; root integration remains CI-pending | Avoid freestanding kernel linkage | High | Implemented / CI pending |
| 7 | Run parser, negative and profile-isolation tests | Depends on stages 3–6 | Standalone CTest 4/4 pass; tests cover malformed data, duplicate IDs, evidence completeness, BOTH handling and empty OS/APP profiles | Expand tests if real output reveals edge cases | Medium | Verified |
| 8 | Run root DAK checks and inspect regression impact | Depends on available local compiler and full repo dependencies | Full root build, boot/VM, hardware and Reaper interpreter were not run in this container | Existing unrelated dependency failures remain separate | Medium | Blocked / CI pending |
| 9 | Document usage and evidence limitations | Depends on stable CLI and Reaper contracts | Build/use guide, TSV schema, exit codes and non-certification boundary documented | Avoid presenting recorded evidence as authenticated proof | High | Verified |
| 10 | Review branch diff and publish PR | Requires all local checks and a clean diff | Separate feature branch and PR; do not merge before CI and review | Keep PR unmerged pending CI/review | High | In progress |

## Known / Inferred / Unknown

- **Known:** The source checklist contains 222 sequential entries in 13 sections and three scope classes. DAK routes OS policy to Reaper and requires a meaningful C implementation anchor for executable-source changes.
- **Inferred:** A profile-specific evidence ledger is the smallest reusable mechanism that covers both OS and ordinary-application cases without conflating their target qualification.
- **Unknown:** Whether the target CI runners have the exact Reaper interpreter/tooling and all full-root build dependencies; whether any target hardware, VM, app, security or legal checks have passed. No checklist item is considered verified by this task merely because the catalog or tool builds.

## Verification log

Host-native checks performed in the isolated build directory:

```sh
cmake -S native/production_readiness -B build/production-readiness -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/production-readiness --parallel 2
ctest --test-dir build/production-readiness --output-on-failure
build/production-readiness/dak-readiness validate native/production_readiness/data/catalog.tsv
build/production-readiness/dak-readiness report os native/production_readiness/data/catalog.tsv native/production_readiness/data/evidence.template.tsv
```

Observed: CMake configure/build succeeded with GNU C 14.2.0; CTest **4/4 passed**; catalog validated as **222 items / 13 sections**; the empty OS ledger returned exit code 3 and reported **148 applicable items, 148 unknown, zero verified**, as expected. The empty app ledger is covered by a passing `WILL_FAIL` CTest case. Profile-isolation tests verify that the shared `[ОБА]` item is evaluated independently for OS and APP.

The Reaper policy test is registered in the root CTest suite when the `projects/reaper` checkout and Python interpreter are present. The Reaper interpreter, full root build, QEMU/real-hardware boot, platform-specific application checks, security scans, load tests, recovery drills and legal review were not executed locally; they remain CI/target/owner work. No checklist item is marked verified by this implementation task.

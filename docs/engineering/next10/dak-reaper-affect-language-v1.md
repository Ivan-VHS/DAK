# NEXT-10 — DAK Reaper Affect Language Extension v1

**Task:** \`dak-reaper-affect-language-v1\`  
**Repository:** \`Ivan-VHS/DAK\`  
**Base:** \`main\`  
**Working branch:** \`feat/dak-reaper-affect-language-v1\`

## Outcome

Deliver one bounded expressive-language system shared by a DAK-owned Reaper policy module and a native C17 host contract. The profile must be explicit and user/application/policy selected; it must never infer a person's emotional or psychological state. No kernel, device or privileged effects are in scope.

## Known / Inferred / Unknown

- **Known:** DAK owns OS-specific policy and integration; Reaper owns the general language/compiler. The repository pins Reaper as a submodule. Reaper v1 supports modules, functions, lists and \`::\` pipeline composition.
- **Known:** DAK's native Reaper integration uses C17 and has CMake/CTest plus a native Reaper heritage workflow.
- **Inferred:** A DAK-owned policy module and a host-side C profile contract are the smallest compatible executable increment without altering the Reaper compiler.
- **Unknown:** Whether an eventual upstream Reaper typed grammar extension will be accepted and when DAK can safely bump its compiler submodule. This increment does not depend on that unknown.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect DAK ownership, Reaper pin, policy grammar, C17 runtime, build and CI | Relevant files and pin inspected | Reaper source changes are outside DAK ownership | High | Verified |
| 2 | Freeze the ten-channel profile, bounds, provenance and guard constraints | Same channel order/ranges in C and Reaper | Divergent policy/native semantics; reconcile from this contract | High | Verified |
| 3 | Implement the native profile ABI, presets, transforms and diagnostics | C17 library compiles with strict warnings; unit tests pass | Structure/ABI drift; fixed version and sizes | High | Implemented; awaiting CI |
| 4 | Implement Reaper policy functions for presets, validation, modifiers, blending and directives | Source check and assertions pass under tree-walk and VM | Pinned grammar may reject a construct; stay within v1 syntax | Medium | Implemented; awaiting CI |
| 5 | Register native library and CTest target | Clean CMake configure/build and focused CTest pass | Root build has optional targets; build the narrow target | High | Implemented; awaiting CI |
| 6 | Integrate tests into existing Reaper OS heritage workflow | Workflow includes both new source/test and C test targets | Avoid duplicate workflow and broad source churn | High | Implemented; awaiting CI |
| 7 | Run native and Reaper regression suites | Exact test commands and outputs recorded | No local submodule/toolchain available; CI is fallback evidence | Medium | In progress |
| 8 | Review bounds, ABI versioning, deterministic rounding and guardrails | Negative/boundary tests and full diff review | Incorrect fixed-point arithmetic; add edge cases | High | In progress |
| 9 | Publish feature contract and task ownership manifest | Docs align with implemented API and status | Do not imply compiler or kernel features not present | High | Implemented |
| 10 | Open reviewable PR and record unresolved upstream compiler work | PR #490 contains the scoped changes; CI state remains explicit | CI may be pending or blocked; do not merge automatically | High | PR opened; CI queued |

## Execution log

- Repository inspection complete; no Reaper compiler modifications planned.
- Working branch created.
- Native C sources and Reaper policy/tests added; the C17 library and CTest target are registered.
- Reaper source and conformance checks are wired into tree-walk and VM CI steps.
- PR #490 opened. The DAK Reaper heritage, Reaper contract and native static-analysis jobs were observed queued; no check is marked passed.
- Subsequent stages must be marked verified only after actual build/test or CI evidence.

## Out of scope

- User emotion or mental-health inference.
- New Reaper grammar tokens, built-in types, compiler IR opcodes or general operators.
- Kernel enforcement, privileged effects, device access, process launch, persistent personalization or autonomous profile switching.
- Generative text model implementation.

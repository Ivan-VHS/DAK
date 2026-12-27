# NEXT-10 — K3 computation workbench v1

**Repository:** Ivan-VHS/Kaskad  
**Base:** `main`  
**Execution branch:** `feat/k3-computation-workbench-v1`  
**Scope:** bounded Reaper K3 exact-operation catalog plus cumulative research-workspace quota decision.  
**Non-goals:** hosted SaaS, authentication, billing, a JavaScript runtime, dynamic portal UI, theorem/proof mutation or replacement of the Python reference package.

## Known / Inferred / Unknown

- **Known:** `vhs/k3_exact.rpr` already implements bounded canonical parsing, formatting, signed addition/subtraction and multiplication with a 128-position coefficient bound. The Reaper workflow checks and executes `vhs/tests/k3_exact.rpr`.
- **Known:** the tenancy policy already validates workspace scope and reproducible per-run step/memory envelopes; negative quota limits are used by the supplied source convention to mean unlimited.
- **Inferred:** comparison, positional analysis, Euclidean radix division, modular residue and cumulative quota reporting extend existing contracts without changing K3 definitions.
- **Unknown:** whether a future interactive shell is desirable; the current static-site contract excludes a new JavaScript runtime and the current tenancy contract is not a hosted service.

## Ten stages

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect repository, language boundary, current K3 kernel and both CI workflows | Source inventory and current public contracts | Stop rather than bypass language ownership | High | Verified |
| 2 | Freeze the bounded API and negative-number conventions | Canonical K3 syntax and coefficient order; explicit Euclidean identity for negative division | Keep value equality distinct from structural equality | High | Verified |
| 3 | Extend Reaper K3 analysis and radix operations | `vhs/k3_exact.rpr`; bounded errors; no whole-value machine-integer conversion | Preserve the 128-position ceiling | High | In progress |
| 4 | Add a cumulative quota decision to workspace policy | Existing tenant scope and reproducible compute record remain independent gates | Pure decision only; no hidden persistence or billing | High | In progress |
| 5 | Add positive, negative and boundary regression cases | Reaper contract and workspace VM tests must assert exact records | Use the repository's existing Reaper test harness | High | In progress |
| 6 | Run Reaper syntax and VM conformance workflows | `vhs-language-integration.yml` and `reaper-saas-research-workspace.yml` | If upstream Reaper ref is unavailable, record exact CI blocker | Medium | Ready |
| 7 | Publish function catalogue, bounds and evidence boundary | K3 computation workbench spec, tenancy doc, evidence index | Do not describe the workbench as a hosted SaaS or proof system | High | In progress |
| 8 | Review the complete diff and stable diagnostics | No mathematical sources or proof statuses changed; changed paths match forecast | Reconcile any unexpected workflow path coverage | High | Predicted |
| 9 | Open focused PR and inspect checks/review state | PR contains only the exact kernel, quota policy, tests and docs | Do not merge or release without a separate request | High | Predicted |
| 10 | Refresh the next horizon from CI and reviewer evidence | Branch, PR and run results captured; unresolved gaps stated | Any further UI/hosted work requires a separate architecture decision | Medium | Predicted |

## Execution record

This plan is rolling. A stage becomes **Verified** only after the relevant GitHub source or workflow proves it. The Python compatibility package remains intact; no new JavaScript validator, generator, test, runtime dependency or web application is introduced.

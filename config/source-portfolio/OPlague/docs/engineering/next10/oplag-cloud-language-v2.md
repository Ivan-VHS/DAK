# OPLAG Cloud Language v2 — NEXT-10 Forecast

**Status:** implementation in progress  
**Branch:** feat/oplag-cloud-language-v2  
**Primary workstream:** Language Engineering (OPLAG grammar and static compiler)  
**Safety boundary:** declarative cloud planning only; no network calls, provisioning, remote execution, credentials, or driver/device operations.

## Known / Inferred / Unknown

- **Known:** OPLAG v1 is a line-oriented static manifest compiler. Its v1 manifest and fixed deny-by-default policies must remain unchanged in meaning.
- **Known:** OPlague is an offline-first, read-only inspection workbench. Cloud transport is separately specified as contract-only.
- **Inferred:** cloud compute planning belongs in OPLAG's declarative platform-manifest surface, not in OPL's local evidence-inspection runtime.
- **Unknown:** no provider SDK, deployment credential, cloud tenant or live cloud target is configured; none is needed for this language-level task.

## Rolling ten-stage horizon

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect OPLAG grammar, manifest schema, cloud contract and repository routing | Read current compiler, tests, schemas, workstream map and safety contract | Keep OPL .opl and OPLAG .oplag separate | High | Verified |
| 2 | Define a backward-compatible OPLAG v2 cloud-plan contract | Versioned grammar, bounded resource model and explicit non-goals documented | Retain v1 unchanged; v2 gets a distinct manifest schema | High | Verified |
| 3 | Implement cloud declarations and semantic validation | Parser and semantic checks are committed; CI test execution is the remaining gate | Reject unknown or cross-cloud references; fail closed | High | In progress |
| 4 | Emit deterministic oplag.manifest.v2 output | New schema accepts v2 only; v1 output remains unchanged | Avoid silently adding fields to v1 manifest | High | Predicted |
| 5 | Add an end-to-end cloud example and adversarial tests | Example and boundary-focused tests are committed; runtime test result pending | Keep provider values metadata-only | High | In progress |
| 6 | Update language profile and local workstream metadata | Both local profiles and federation language profile updated; schema validation remains pending | Do not claim provider runtime or provisioning support | Medium | In progress |
| 7 | Add dedicated OPLAG CI coverage | Workflow runs OPLAG compile, tests and schema checks on PRs | Existing OPL workflow does not cover the OPLAG compiler paths | High | Predicted |
| 8 | Publish the complete English language reference and examples | Full English reference, README links and example are committed | Clearly distinguish static planning from real cloud operations | High | Verified |
| 9 | Run focused and repository-level verification | GitHub Actions run 48228249813 exists for the head SHA but remains queued; no test result is claimed | Remote runner queue is an external verification dependency | Medium | In progress |
| 10 | Open a reviewable pull request and report remaining gaps | Draft PR #388 is open against main; merge remains intentionally untouched | Do not merge or deploy without explicit request | High | In progress |

## Acceptance contract

- oplag 1 continues to emit the existing oplag.manifest.v1 shape.
- oplag 2 supports typed, bounded, provider-neutral cloud resource declarations.
- Unknown references, duplicate identifiers, invalid topology, resource over-allocation and dependency cycles fail with stable OPLAG diagnostics.
- Generated cloud plans are deterministic data only.
- Network access, provider API calls, provisioning, secret resolution, remote code execution and all driver/device mutation remain impossible in this compiler.
- English is the source language for the new feature specification, grammar documentation, example and diagnostics.


## Execution snapshot

- Branch diff: 25 commits ahead of `main`, 15 changed files, 1,986 additions and 18 deletions (GitHub compare result).
- Draft pull request: https://github.com/Ivan-VHS/OPlague/pull/388.
- Dedicated OPLAG workflow run: https://github.com/Ivan-VHS/OPlague/actions/runs/48228249813 — queued at last inspection; tests, schema semantics and build have not yet been verified by a runner.
- Static review confirms separate v1/v2 manifest paths in the compiler and a bounded provider/resource/dependency model. This is source inspection, not a substitute for executed tests.

# NEXT-10 — DAK Neuro Code Improvement v1

## Outcome

Provide a model-backed, host-side code improvement loop that analyzes committed DAK source changes, emits evidence-based findings and safe unified-diff proposals, and never runs model-generated commands or applies/merges patches unattended.

## Known / Inferred / Unknown

- **Known:** DAK separates freestanding kernel code from host tools; the root native C baseline is C11; Python is already used for host tooling; CI runs Python unittest discovery and CMake/CTest.
- **Known:** DAK requires a meaningful C implementation anchor and regression coverage for executable source changes. The language profile identifies Python as an existing compatibility/tooling language, not the preferred language for new OS policy.
- **Inferred:** A developer-side model adapter can remain host tooling if native C owns source-path/resource admission and the adapter has no privileged host effects.
- **Unknown:** The provider, data-retention terms, model identifier and API credentials the repository owner will configure.
- **Unknown:** Whether the chosen model improves defect detection across DAK. This requires a future labeled review/evaluation set.

## Ten-stage forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect DAK agent, build, CI, policy and language boundaries | Repository source and manifests inspected | Extend an existing host tool only if it has the right ownership boundary | High | Verified |
| 2 | Define source, privacy, patch and execution invariants | C gate, budgets, protected paths and explicit apply consent documented | Fail closed for unknown paths and malformed data | High | Verified |
| 3 | Implement allocation-free C11 source admission gate | Strict C11 compile and native regression tests | Keep freestanding/kernel targets independent | High | Verified |
| 4 | Implement host model adapter and bounded Git collector | Unit tests cover redaction, endpoint validation, provider response and output parsing | Keep the offline test path credential-free | High | Verified |
| 5 | Validate model patches without executing them | Git apply check; protected paths and file creation/deletion rejected | Reject malformed or ambiguous diffs | High | Verified |
| 6 | Add explicit patch-application handshake | Exact SHA-256, matching HEAD and clean tracked tree/index | Fail on stale HEAD or mismatched digest | High | Verified |
| 7 | Integrate CMake, CTest and Python regression coverage | Native and Python CI discover the new tests | Keep tests independent of model credentials | High | Verified |
| 8 | Add opt-in GitHub automation and artifact reporting | Trusted main push/manual workflow; missing API key skips provider call | Never expose provider key to pull-request code | High | In progress |
| 9 | Document provider setup, data handling and operations | Usage/limitations match the CLI | Provider-dependent behavior remains unverified until configured | High | In progress |
| 10 | Review full diff and run final checks | Strict compiler build, C test, Python tests, root integration and diff review | Full repository CI may require GitHub Actions after push | Medium | In progress |

## Implementation decisions

- C11 owns source path admission and bounded file-count/file-size checks. It is allocation-free, reentrant and independent of the kernel.
- Python is only the host-side Git/HTTPS transport and workflow adapter; it does not implement OS policy, privileged operations or kernel behavior.
- Model output is restricted to bounded JSON and a unified diff. No generated shell command or script is executed.
- Protected DAK areas are findings-only. Applying a patch requires a separate command, exact patch hash and unchanged base commit.
- GitHub automation runs only on trusted main pushes or explicit workflow dispatch, not on untrusted pull-request code with provider secrets.

## Verification record

- Standalone C11 shared-library build with -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror: PASS.
- Standalone C11 native policy tests: PASS (DAK neuro policy contracts passed).
- Python neuro-improve unit tests: PASS (7 tests).
- Root CMake/CTest, full repository Python suite and GitHub Actions execution: NOT RUN in the integration workspace; validate through repository CI after pushing the branch.
- Live provider request and model quality: NOT RUN; no endpoint, model or API key was supplied.

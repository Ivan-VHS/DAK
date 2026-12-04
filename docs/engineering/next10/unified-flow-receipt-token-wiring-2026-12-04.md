# NEXT-10 — Unified Flow receipt-token wiring

**Date:** 2026-12-04  
**Scope:** Connect the existing DAK coordinator workflow's narrowly scoped cross-repository token to the metadata-only receipt publisher. Preserve the no-token dry-run behavior and all draft-PR / no-main-write boundaries.

## Known / Inferred / Unknown

- **Known:** `tools/open_migration_receipts.py` reads `IVAN_VHS_SYNC_TOKEN` from its process environment and returns `validated-no-write` when it is absent.
- **Known:** `.github/workflows/unified-migration.yml` supplied the secret to the source checkout action but omitted it from the environment of the step that launches the receipt publisher.
- **Known:** The publisher requests only draft receipt PRs and writes to migration branches, not default branches.
- **Inferred:** The missing step-level environment mapping made the publisher's write path unreachable from this coordinator, even when the repository secret exists.
- **Unknown:** Whether `IVAN_VHS_SYNC_TOKEN` is configured in GitHub repository secrets, and whether its permissions cover every target repository. Secret values are not inspected or disclosed.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Read DAK ownership rules and NEXT-10 process | None | DAK agent instructions and forecast read | Keep the change within DAK orchestration | High | Verified |
| 2 | Trace coordinator, publisher and token variable end-to-end | Stage 1 | Same variable name and process environment confirmed | No secret contents are read | High | Verified |
| 3 | Add step-scoped secret environment mapping | Stage 2 | Publisher step receives `IVAN_VHS_SYNC_TOKEN` | Secret remains scoped to one step | High | In progress |
| 4 | Add a regression test for workflow-to-tool wiring | Stage 3 | Test asserts the mapping and publisher invocation share the same step | Use existing unittest convention | High | Predicted |
| 5 | Test the publisher's environment variable contract | Stage 4 | Tool default and environment lookup match workflow | Avoid network/API calls in unit tests | High | Predicted |
| 6 | Preserve the no-token no-write path | Stage 3 | Existing `validated-no-write` branch remains unchanged | Missing credentials must never become a failure that blocks validation | High | Verified |
| 7 | Preserve metadata-only and draft-only policies | Stage 3 | No source copying, execution or default-branch writes introduced | No policy broadening | High | Verified |
| 8 | Run focused and repository CI checks | Stages 4–7 | Relevant tests and required checks pass | Report pending/failed checks accurately | Medium | Predicted |
| 9 | Open a draft PR for review | Stage 8 | PR targets main and includes only the wiring/test/forecast changes | No self-merge | High | Predicted |
| 10 | After approval, verify one controlled package-to-receipt run | Stage 9 | Target receives a draft inbox PR or explicit no-secret dry-run result | Requires configured secret and target access | Medium | Predicted |

## Safety invariants

- Never log, print or inspect the token value.
- Never pass the secret to package parsing or peer source execution.
- The secret is available only to the step that validates the package and opens receipt PRs.
- If the secret is not configured, validation still succeeds without cross-repository writes.
- Receipt PRs remain drafts; no default branch is written or merged by this workflow.

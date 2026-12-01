# DAK — QWEN FORGE boundary v1

QWEN FORGE is an optional external user-space developer tool. It may inspect DAK repository metadata, prepare plans and propose reviewable changes. It is not a DAK subsystem, build dependency, kernel component, boot service, privileged process, driver, network service or part of a DAK image.

Its Python runtime remains outside the Reaper OS-policy layer and the C11 freestanding boot/architecture boundary.

## Allowed use

- Read repository source, contracts and CI metadata only after confirming that the selected provider may receive the selected context.
- Produce a JSON plan with repository-relative paths, SHA-256 preconditions and recommended validation evidence.
- Apply accepted changes only in a separate Git worktree.
- Prepare a separate PR for each affected repository and document dependency order.

## Prohibited use

- No direct pushes to protected/default branches and no branch-rule bypass.
- No automatic submodule advancement or rewriting `federation/repositories.v1.json` pins without a separately reviewed source-update task.
- No kernel, boot, firmware, driver, device, registry or privileged host mutation.
- No cloud requests containing credentials, secrets, private inventory or files prohibited by repository data policy.
- No claim that a profile, host test or initialized submodule proves native kernel implementation.

## Merge and evidence gates

Keep `main` governed by active required CI and review rules before enabling auto-merge. An agent-generated PR is a proposal, not approval. Merge only after the configured branch rules and required checks pass and the required human review is complete.

The profile and workflow added with this PR validate repository-specific advisory metadata only. They do not activate branch protection, rulesets or auto-merge.

# GitHub repository governance — DAK

This document separates controls tracked in Git from settings enforced by GitHub. A policy document, CODEOWNERS file or workflow does not by itself activate a remote branch rule.

## Tracked controls

The repository now tracks:

- `.github/CODEOWNERS` — current ownership defaults to `@Ivan-VHS`.
- `.github/PULL_REQUEST_TEMPLATE.md` — subsystem ownership, runtime boundaries, compatibility and evidence checklist.
- `.github/ISSUE_TEMPLATE/` — structured bug and architecture-proposal intake; public issues are not the vulnerability channel.
- `SECURITY.md` — private vulnerability disclosure policy.
- `.github/workflows/ci.yml`, `.github/workflows/completeness-check.yml`, `.github/workflows/reaper-contracts.yml` and `.github/workflows/native-static-analysis.yml` — host tests, JSON Schema, Reaper coverage, Clang-Tidy, documentation and repository-layout checks.
- `.github/workflows/release-iso.yml` — controlled ecosystem release workflow.

The current CODEOWNERS file has one maintainer owner. Do not invent specialist teams or path owners that do not exist.

## Desired `main` ruleset

Configure the GitHub repository ruleset for `main` with:

1. Require a pull request; block direct pushes, branch deletion and force-push.
2. Require **two approving reviews** and require CODEOWNERS review. Dismiss stale approvals after new commits and require review conversations to be resolved.
3. Require signed commits.
4. Require the successful status checks produced by DuckOS CI and the repository completeness gate. Select the exact check contexts from a completed workflow run; do not guess their display names.
5. Require the branch to be up to date before merge.
6. Restrict bypass to a documented emergency process; do not silently exempt routine administrator pushes.
7. Use squash merge for reviewed feature PRs and Conventional Commit titles.

Two-review enforcement requires at least two eligible reviewers with repository access. If the maintainer roster cannot satisfy that rule, the ruleset should remain visibly blocked or be revised explicitly by the owner; do not claim that two-person review is happening when only one reviewer is available.

## Required status-check families

The exact required contexts must be selected from the GitHub UI after the current workflows have run. The minimum evidence families are:

- DuckOS CI: supported host test matrix, Mora tests and Native CMake/CTest.
- Repository completeness gate: metadata/schema validation, documentation integrity, capability profile, layout registry and Node contract tests.
- Boot/release workflows for changes that affect image generation, Limine inputs, kernel entry or BIOS/UEFI behavior.

A successful unit test does not replace QEMU evidence for a changed boot path. A QEMU marker does not qualify physical hardware or a user session.

## Security settings

- Enable private vulnerability reporting for the repository so the link in `.github/ISSUE_TEMPLATE/config.yml` has an active destination.
- Keep secret scanning and push protection enabled where supported by the repository plan.
- Protect the default branch and review workflow changes with CODEOWNERS.
- Use least-privilege workflow permissions and `persist-credentials: false` for read-only checkout jobs unless a later step explicitly needs a write token.

## Observed ruleset state — 2026-12-02

The active repository ruleset `DAK Hyper-Velocity Main` targets `refs/heads/main`, but its current rule list contains only branch-deletion protection. It does **not** currently require successful status checks, pull requests, signed commits or approvals. The older `Auto-Merge Ruleset` is disabled.

The tracked verified-auto-merge policy is being expanded to wait for the Repository completeness gate, Repository automation contract, Reaper contract tests, Native kernel contract and boot ISO evidence, and DAK Native Static Analysis workflows. This workflow-level admission gate is not a substitute for GitHub branch-protection required checks.

The exact required-check contexts still need to be enabled in repository Settings after successful runs. The active ruleset must be updated there to require pull requests, approvals, CODEOWNERS review, signed commits and selected status checks. The available repository connection can inspect the ruleset but cannot edit its remote rule configuration.

## Verification record

Remote ruleset state, approval count, signed-commit enforcement, required-check selection, private reporting and secret-scanning availability are not observable from tracked repository files. Record their actual GitHub settings and review date here only after checking the repository's Settings pages. Until then, the machine-readable layout registry marks remote branch rules as unverified.

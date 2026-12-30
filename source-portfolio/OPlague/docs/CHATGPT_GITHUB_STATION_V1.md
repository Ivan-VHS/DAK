# OPlague Steward Station v1

OPlague's VHS Agent/GitHub integration is a full repository engineering station with two explicit modes.

## Modes

- **Review** is the default. It can search and read repository files, inspect CI status, diagnose defects and publish a report to the triggering issue/PR.
- **Implement** is explicit. Trigger it with `/oplage implement <task>` in an issue/PR comment or select `implement` in the manual workflow dispatch. It creates one `ai/oplage/<slug>-<run-id>` feature branch, edits source/tests/docs, can create an issue, inspects CI and opens a pull request into `main`.

Other `/oplage` commands and normal PR events remain review-only.

## Available work

The station can inspect the repository, search code, read files, create an isolated feature branch, write or update supported text files, open a PR, create issues, read check-runs/statuses and rerun failed jobs. Each implementation run is limited to ten GitHub tool operations.

## Protected boundaries

The station cannot write directly to `main`, `master` or release branches; edit `.github/**`, `.architecture/**`, `.vhs/**`, `security/**`, `AGENTS.md`, `SECURITY.md`, `CODEOWNERS`, `LICENSE` or `Cargo.lock); read secrets; approve or merge PRs; enable auto-merge; bypass protection; change repository settings; deploy; or publish releases.

All code changes remain reviewable PRs. CI results must be read from GitHub; model output is not evidence that a test passed.

## OPlague product boundary

The station can develop OPlague source code, policy contracts, tests and docs. It is not a privileged Windows service. The desktop workbench's package inspection remains non-mutating by default. Real driver installation/update/removal must use the separate Pytyliki-owned native broker defined by Steward architecture, with independent target/package revalidation, a verified recovery point, approval bound to the exact plan hash, transaction journaling, post-operation verification and recovery. This workflow never executes inspected driver/package payloads.

## Activation

Configure `OPENAI_API_KEY` as a GitHub Actions secret and optionally set `OPENAI_MODEL` as a repository Actions variable. The workflow uses the OpenAI Responses API with function calling. VHS Agent currently uses the OpenAI API; API credentials and billing are managed by the provider.

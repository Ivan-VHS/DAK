# GitHub Copilot code review instructions

Read `AGENTS.md`, `CONTRIBUTING.md` and the relevant safety/ABI documentation before reviewing. Review the proposed diff against its base; report regressions introduced by this change, not unrelated baseline debt.

## Finding quality

- Report only concrete, actionable defects. Anchor each finding to the smallest changed line range and explain a triggering input or execution path, the impact, and why this diff causes it.
- Use `[P1]`, `[P2]` or `[P3]` in finding titles. Reserve P1 for serious correctness, safety, data-integrity or compatibility failures; use P2 for normal defects and P3 only for substantive low-impact issues.
- Do not invent test results, hardware observations, compiler support or reproducibility claims. State uncertainty and missing evidence explicitly.
- Avoid style-only comments, speculative refactors, duplicate findings and generic requests to add tests. Do not bypass the repository's approval policy or complete a merge yourself.

## Pytyliki-specific review

- Preserve the C11 public ABI, structure layout, ownership, calling conventions, error contracts and serialized formats. Public changes must be deliberately versioned and tested against consumers.
- Check integer overflow, signedness, alignment, buffer sizes, pointer lifetime, allocation failure, cleanup paths, concurrency and platform-specific behavior.
- Hardware discovery and diagnostics stay bounded and read-only by default. Flag implicit register writes, firmware/BIOS changes, clock or voltage control, affinity changes, driver installation, or other host mutation.
- Distinguish measured host data from synthetic fixtures, estimates and reference models. Never treat a mock or unsupported platform path as real hardware evidence.
- Verify supported CPU instruction sets and operating-system capabilities before code uses them. Keep fallback behavior and feature detection consistent.
- Check negative, malformed-input, boundary and failure-path tests. Prefer the repository's CMake/CTest and documented validation workflows; report commands as pending unless CI evidence exists.
- For Reaper integration, inspect the versioned contract and both producer/consumer behavior. Do not move application policy into the native processor layer.

## Approval and merge policy

- Never merge a pull request manually. GitHub Auto-Merge owns the merge operation after the repository's configured requirements are satisfied.
- When repository-level Copilot auto-approval is explicitly enabled and Copilot approvals are configured to count toward merge requirements, submit an `APPROVE` review only when this review finds no unresolved P1/P2 defects, the diff respects this repository's contracts, and every applicable required CI/status check has completed successfully.
- If a P1/P2 defect exists, request changes and explain the exact trigger and impact. If CI is pending/failed, required evidence is missing, or review confidence is insufficient, do not approve; leave a clear comment describing the blocker.
- Never treat an approval assessment, a green unrelated workflow, or an absence of findings as a substitute for required test evidence.
- Do not dismiss human review requirements, branch protection, required status checks, merge queues, or code-owner controls to make auto-merge succeed.

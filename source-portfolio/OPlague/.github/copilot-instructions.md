# GitHub Copilot code review instructions

Read `AGENTS.md`, `CONTRIBUTING.md` and the relevant security/evidence policies before reviewing. Review the proposed diff against its base; report regressions introduced by this change, not unrelated baseline debt.

## Finding quality

- Report only concrete, actionable defects. Anchor each finding to the smallest changed line range and explain the input or execution path, the impact, and why this diff causes it.
- Use `[P1]`, `[P2]` or `[P3]` in finding titles. Reserve P1 for serious security, privacy, evidence-integrity or data-loss failures; use P2 for normal defects and P3 only for substantive low-impact issues.
- Separate confirmed facts from heuristics, candidates and assumptions. Do not invent scan results, signatures, compatibility verdicts or test outcomes.
- Avoid style-only comments, speculative refactors, duplicate findings and generic requests to add tests. Do not bypass the repository's approval policy or complete a merge yourself.

## OPlague-specific review

- Preserve the read-only-by-default inspection boundary. Flag driver installation/removal/loading, service control, registry mutation, firmware changes, privileged host writes, archive extraction or execution unless a separately reviewed feature explicitly authorizes and bounds that behavior.
- Treat INF, ZIP, PE, catalog, manifest and metadata inputs as untrusted. Check parser limits, entry counts, path traversal, malformed/truncated records, decompression bounds, resource exhaustion and cleanup.
- Keep evidence concepts separate: a hash is identity evidence, a signature result is signature evidence, publisher trust is a separate decision, and a hardware-ID match is only a candidate—not proof of compatibility or safety.
- Verify that inspected bytes cannot change between hashing and analysis without detection. Preserve provenance, stable identifiers and reproducible reports.
- Keep findings explainable and scoped to the evidence actually observed. Structural heuristics are not malware verdicts.
- Prevent serial numbers, private inventory, secrets, local user paths and proprietary driver payloads from leaking into fixtures, logs or reports.
- Check Windows-specific behavior and platform fallbacks explicitly. Tests should include malformed, stale, mutated, boundary and unsupported inputs.

## Approval and merge policy

- Never merge a pull request manually. GitHub Auto-Merge owns the merge operation after the repository's configured requirements are satisfied.
- When repository-level Copilot auto-approval is explicitly enabled and Copilot approvals are configured to count toward merge requirements, submit an `APPROVE` review only when this review finds no unresolved P1/P2 defects, the diff respects this repository's contracts, and every applicable required CI/status check has completed successfully.
- If a P1/P2 defect exists, request changes and explain the exact trigger and impact. If CI is pending/failed, required evidence is missing, or review confidence is insufficient, do not approve; leave a clear comment describing the blocker.
- Never treat an approval assessment, a green unrelated workflow, or an absence of findings as a substitute for required test evidence.
- Do not dismiss human review requirements, branch protection, required status checks, merge queues, or code-owner controls to make auto-merge succeed.

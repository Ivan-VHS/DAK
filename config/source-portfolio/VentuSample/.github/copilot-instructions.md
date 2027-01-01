# GitHub Copilot code review instructions

Read `AGENTS.md`, `CONTRIBUTING.md` and the relevant DSP, format and plugin contracts before reviewing. Review the proposed diff against its base; report regressions introduced by this change, not unrelated baseline debt.

## Finding quality

- Report only concrete, actionable defects. Anchor each finding to the smallest changed line range and explain a triggering audio/configuration input, the impact, and why this diff causes it.
- Use `[P1]`, `[P2]` or `[P3]` in finding titles. Reserve P1 for serious audio corruption, data loss, unsafe resource lifetime or compatibility failures; use P2 for normal defects and P3 only for substantive low-impact issues.
- Do not invent listening results, benchmark outcomes, format support or test results. State uncertainty and missing evidence explicitly.
- Avoid style-only comments, speculative refactors, duplicate findings and generic requests to add tests. Do not bypass the repository's approval policy or complete a merge yourself.

## VentuSample-specific review

- Preserve deterministic rendering and the separation between the DSP core and optional desktop/UI layers. A UI or host-shell test is not evidence that the DSP core works independently.
- Check sample rate, channel count, frame count, bit depth, float ranges, normalization, clipping, denormals, numeric precision, buffer sizing and format metadata at every affected boundary.
- Verify that random streams and seeded generation remain deterministic and independent across domains. Flag hidden dependence on wall-clock time, process state or machine-specific paths.
- Keep expensive rendering and blocking I/O off the Qt event thread. Check worker cancellation, joining, reentrancy, plugin lifecycle and resource ownership.
- Validate user-controlled parameters before rendering or writing output. Bound input samples, generated frames, memory use and execution time.
- Preserve offline/local-first behavior. Flag hidden network access, telemetry, implicit sample uploads, or portable presets that unexpectedly embed local sample paths.
- Keep copyright, authorship and licence provenance explicit. Do not claim that generated or imported audio is automatically rights-cleared.
- Check deterministic core tests and CMake/CTest coverage. For audio changes, distinguish numerical evidence from subjective listening claims and real-time playback claims.

## Approval and merge policy

- Never merge a pull request manually. GitHub Auto-Merge owns the merge operation after the repository's configured requirements are satisfied.
- When repository-level Copilot auto-approval is explicitly enabled and Copilot approvals are configured to count toward merge requirements, submit an `APPROVE` review only when this review finds no unresolved P1/P2 defects, the diff respects this repository's contracts, and every applicable required CI/status check has completed successfully.
- If a P1/P2 defect exists, request changes and explain the exact trigger and impact. If CI is pending/failed, required evidence is missing, or review confidence is insufficient, do not approve; leave a clear comment describing the blocker.
- Never treat an approval assessment, a green unrelated workflow, or an absence of findings as a substitute for required test evidence.
- Do not dismiss human review requirements, branch protection, required status checks, merge queues, or code-owner controls to make auto-merge succeed.

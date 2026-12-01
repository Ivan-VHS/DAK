# GitHub Copilot code review instructions

Read `AGENTS.md`, `CONTRIBUTING.md`, the affected subsystem contracts and relevant build/test workflows before reviewing. Review the proposed diff against its base; report regressions introduced by this change, not unrelated baseline debt.

## Finding quality

- Report only concrete, actionable defects. Anchor each finding to the smallest changed line range and explain a triggering boot, runtime, device or user action, the impact, and why this diff causes it.
- Use `[P1]`, `[P2]` or `[P3]` in finding titles. Reserve P1 for boot failure, memory corruption, privilege-boundary bypass, data loss or serious compatibility failures; use P2 for normal defects and P3 only for substantive low-impact issues.
- Distinguish implemented native behavior from host tooling, simulation, reference previews and planned work. Do not invent hardware results or claim an untested boot path works.
- Avoid style-only comments, speculative refactors, duplicate findings and generic requests to add tests. Do not approve or merge a pull request.

## DAK-specific review

- Treat Reaper as the canonical language for DAK system policy, services and application behavior. Keep low-level boot and architecture mechanisms narrowly scoped; flag new parallel implementations of system policy without an explicit ownership contract.
- Preserve boot protocol, ELF layout, memory-map, allocator, process, syscall, driver ABI, IPC, package and on-disk contracts. Public changes must be additive or explicitly versioned.
- Check integer overflow, alignment, physical/virtual range boundaries, page ownership, lifetime, concurrency, interrupt context and cleanup paths. Never accept unchecked arithmetic at a hardware or memory boundary.
- Keep device, firmware, driver, process, mount and host-system mutation explicit and capability-gated. Ordinary inspection/build/test paths must not silently install drivers, alter firmware or weaken host security.
- Bound untrusted boot data, archive entries, manifests, IPC messages, queues, allocations, recursion and execution time. Reject traversal, malformed lengths and unsupported ABI versions.
- Preserve offline/local-first behavior and explicit network boundaries. Check cancellation, rollback and recovery paths where state can change.
- For Reaper and Pytyliki integration, inspect both sides of the versioned contract and the correct merge order. Do not treat a passing host-side policy test as evidence of a native kernel capability.
- Require exact build/test evidence for boot, ISO and QEMU claims. A smoke test proves only the tested machine profile and path.

## Approval and merge policy

- Never merge a pull request manually. GitHub Auto-Merge owns the merge operation after the repository's configured requirements are satisfied.
- When repository-level Copilot auto-approval is explicitly enabled and Copilot approvals are configured to count toward merge requirements, submit an `APPROVE` review only when this review finds no unresolved P1/P2 defects, the diff respects this repository's contracts, and every applicable required CI/status check has completed successfully.
- If a P1/P2 defect exists, request changes and explain the exact trigger and impact. If CI is pending/failed, required evidence is missing, or review confidence is insufficient, do not approve; leave a clear comment describing the blocker.
- Never treat an approval assessment, a green unrelated workflow, or an absence of findings as a substitute for required test evidence.
- Do not dismiss human review requirements, branch protection, required status checks, merge queues, or code-owner controls to make auto-merge succeed.

# GitHub Copilot code review instructions

Read `AGENTS.md`, `CONTRIBUTING.md`, the affected subsystem contracts and relevant build/test workflows before reviewing. Review the proposed diff against its base; report regressions introduced by this change, not unrelated baseline debt.

## Finding quality

- Report only concrete, actionable defects. Anchor each finding to the smallest changed line range and explain a triggering boot, runtime, device or user action, the impact, and why this diff causes it.
- Use `[P1]`, `[P2]` or `[P3]` in finding titles. Reserve P1 for boot failure, memory corruption, privilege-boundary bypass, data loss or serious compatibility failures; use P2 for normal defects and P3 only for substantive low-impact issues.
- Distinguish implemented native behavior from host tooling, simulation, reference previews and planned work. Do not invent hardware results or claim an untested boot path works.
- Avoid style-only comments, speculative refactors, duplicate findings and generic requests to add tests. Do not bypass the repository's approval policy or complete a merge yourself.

## DAK-specific review

- Treat Reaper as the canonical language for DAK system policy, services and application behavior. Keep low-level boot and architecture mechanisms narrowly scoped; flag new parallel implementations of system policy without an explicit ownership contract.
- Preserve boot protocol, ELF layout, memory-map, allocator, process, syscall, driver ABI, IPC, package and on-disk contracts. Public changes must be additive or explicitly versioned.
- Check integer overflow, alignment, physical/virtual range boundaries, page ownership, lifetime, concurrency, interrupt context and cleanup paths. Never accept unchecked arithmetic at a hardware or memory boundary.
- Keep device, firmware, driver, process, mount and host-system mutation explicit and capability-gated. Ordinary inspection/build/test paths must not silently install drivers, alter firmware or weaken host security.
- Bound untrusted boot data, archive entries, manifests, IPC messages, queues, allocations, recursion and execution time. Reject traversal, malformed lengths and unsupported ABI versions.
- Preserve offline/local-first behavior and explicit network boundaries. Check cancellation, rollback and recovery paths where state can change.
- For Reaper and Pytyliki integration, inspect both sides of the versioned contract and the correct merge order. Do not treat a passing host-side policy test as evidence of a native kernel capability.
- Require exact build/test evidence for boot, ISO and QEMU claims. A smoke test proves only the tested machine profile and path.

## DAK architecture and Repository OS review

Review DAK as a layered system and verify each claim against the current source, contracts, CI and evidence. The roadmap is not implementation evidence.

- **Boot foundation:** distinguish the current x86_64 Stage 1/Limine handoff, Boot Info v1 validation and early 4 KiB frame allocator from planned GDT/TSS, IDT, exception handling, higher-half transition and full kernel bring-up. Check firmware-provided pointers, lengths, overflow, alignment, memory-map types, reserved/reclaimable regions and physical-versus-virtual addresses before accepting any access.
- **Kernel boundary:** keep early panic capture, register snapshots, page ownership and allocator invariants deterministic and bounded. Do not claim process isolation, scheduler, syscall ABI, filesystem, drivers, networking or native desktop support unless code and target-specific tests prove them.
- **Reaper policy:** Reaper is the canonical policy and service language. The 40 reference contracts describe policy; they are not kernel enforcement. Keep declaration, canonical IR/code generation, native ABI transport and runtime enforcement as distinct, versioned stages. A generated C structure or `ENFORCE_CONTRACT` macro is not proof that the kernel enforces the rule.
- **Desktop provenance:** Qt 6 Widgets is a host application, not a kernel-launched desktop or native compositor. Treat the browser demo as a reference/illustrative surface unless a live source is wired and evidenced. Every displayed metric must identify whether it is `live`, `simulated` or `static`; never present fixture telemetry as host or kernel measurements.
- **Package and app catalogues:** validate manifests and `.udrv` package metadata through versioned schemas, bounded parsing, artifact digests, explicit capabilities and dependency contracts. Listing a package is not installing it; package inspection must remain read-only unless a separately authorized transaction is implemented.
- **Repository Core:** preserve the distinction between engineering repositories (source, Git, docs, tests, contracts and evidence) and package repositories (packages, artifacts, indexes, signatures, mirrors and snapshots). Do not conflate either with DAK's bootable OS layers. Review the canonical entities—Repository, Package, PackageVersion, Artifact, Snapshot, Channel, Mirror, Signature, SigningKey, Dependency and RepositoryPolicy—only where they are actually defined.
- **Snapshot-first publishing:** a publishable state must be verified and represented by an immutable, provenance-linked snapshot before publication or promotion. Stable/testing/experimental/nightly promotion must be atomic and policy-gated; never accept a direct build-to-stable path or mutable published state without a versioned exception.
- **Trust and evidence:** verify the complete chain from signing key to release/index/artifact, the signer policy, hashes, timestamps, provenance and revocation/rotation behavior. A hash proves byte identity, not publisher trust. Store bounded evidence for publish/promote actions; do not invent health scores or trust verdicts without explicit source data and reproducible computation.
- **Typed dependency model:** distinguish `depends_on`, `conflicts_with`, `provides`, `replaces` and `supersedes`. Check cycles, incompatible providers, replacement semantics, orphaned references and deterministic resolution. APT/RPM-style adapters are drivers, not the canonical ontology.
- **Federation and reproducibility:** validate exact commit/tag/digest pins and dependency compatibility across DAK, Reaper, Pytyliki, Kaskad and package repositories. One commit producing one deterministic artifact is a claim that requires repeat-build evidence, pinned toolchains and digest comparison.
- **Build and boot evidence:** distinguish headless boot/contracts from optional Qt builds. BIOS/UEFI, SMP, QEMU, ISO and hardware claims require the matching matrix job, logs and tested profile. A QEMU smoke test proves only the exact path and configuration exercised.
- **Cross-repository changes:** inspect both producers and consumers of each contract, artifact or ABI. State dependency order and provenance; do not claim ecosystem completion when only one repository changed.

## Approval and merge policy

- Never merge a pull request manually. GitHub Auto-Merge owns the merge operation after the repository's configured requirements are satisfied.
- When repository-level Copilot auto-approval is explicitly enabled and Copilot approvals are configured to count toward merge requirements, submit an `APPROVE` review only when this review finds no unresolved P1/P2 defects, the diff respects this repository's contracts, and every applicable required CI/status check has completed successfully.
- If a P1/P2 defect exists, request changes and explain the exact trigger and impact. If CI is pending/failed, required evidence is missing, or review confidence is insufficient, do not approve; leave a clear comment describing the blocker.
- Never treat an approval assessment, a green unrelated workflow, or an absence of findings as a substitute for required test evidence.
- Do not dismiss human review requirements, branch protection, required status checks, merge queues, or code-owner controls to make auto-merge succeed.

## Shared Ivan-VHS / Infernal Systems context

Before reviewing or implementing changes, read the root [IVAN_VHS_STYLE_MANIFESTO.md](../IVAN_VHS_STYLE_MANIFESTO.md), [SYSTEM_CONTEXT.prompt](../SYSTEM_CONTEXT.prompt), AGENTS.md and CONTRIBUTING.md. Prefer integration over new subsystems; preserve local ownership, safety, ABI/API, license and resource contracts. Require explicit side effects, deterministic behavior where applicable, bounded inputs, real test evidence and synchronized documentation. Use idiomatic host-language style; the shared visual doctrine never overrides a repository's versioned design tokens. Do not include private identity or biometric data in commits. Do not make style-only review findings or weaken the existing approval/merge policy.

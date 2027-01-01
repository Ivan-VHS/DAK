# DAK engineering agreement
> **Shared engineering baseline:** Read [SYSTEM_CONTEXT.prompt](SYSTEM_CONTEXT.prompt) and [IVAN_VHS_STYLE_MANIFESTO.md](IVAN_VHS_STYLE_MANIFESTO.md) alongside this file. This file contains repository-specific rules; the shared context supplies the portfolio-wide workflow and ownership contracts. Preserve this repository's product role, local safety boundaries and authoritative APIs. Where a shared preference conflicts with a local safety, architecture, licensing or compatibility contract, the local contract takes precedence.


DAK and DAK ANTHEM are built in small, verifiable layers in this repository. Keep the implementation understandable to the next person who has to debug a failed boot, a damaged image or an unexpected device boundary.

## Code and architecture

- Prefer plain, idiomatic C, C++ and Python that follows the surrounding module's conventions.
- Use names that communicate responsibility. Keep functions cohesive and control flow direct.
- Add an abstraction when it represents a real boundary or removes meaningful duplication, not to make the architecture look larger.
- Keep comments for invariants, hardware constraints, failure handling and decisions that are not obvious from the code.
- Preserve boot protocol details, ELF layout, driver ABI, package formats, syscall contracts and on-disk structures unless a versioned change is intended.
- Keep freestanding kernel code separate from host tooling and user-space services. Do not accidentally introduce hosted-library dependencies into kernel targets.
- Avoid broad rewrites, mass renames and bulk formatting without a tested baseline.

## Safety and resource boundaries

- Validate every external boundary: bootloader data, memory-map entries, archive headers, package manifests, paths, driver descriptors and IPC messages.
- Check integer arithmetic before computing ranges, offsets, sizes, alignment or allocation lengths.
- Bound memory use, file sizes, entry counts, recursion depth, queue length and execution time where input can be untrusted.
- Reject path traversal, unsafe archive entries, unexpected special files, malformed lengths and unsupported ABI versions.
- Keep host-side diagnostics read-only by default. Any operation that changes host devices, services, mounts, packages or system configuration needs an explicit user-selected action and a narrow scope.
- Do not load untrusted kernel modules, install drivers, alter firmware or weaken host security controls as part of ordinary tests.
- Fail visibly and preserve the original evidence; do not turn an unknown state into a successful result.

## Tests and evidence

- Add a focused regression test for each behavior change, including malformed input and boundary cases where applicable.
- Run the narrowest affected tests first, then the repository's relevant build and integration checks.
- Treat an ISO build and a QEMU boot smoke test as evidence only for the tested machine profile and boot path.
- Distinguish implemented, experimental, host-dependent, simulated and planned functionality in documentation.
- Record the exact command and result when a capability claim depends on a local or CI run.
- Keep generated images, manifests and reports reproducible where practical; verify hashes before trusting transported build inputs.

## Changes and review

- Inspect callers, tests, build scripts and versioned contracts before changing a public interface.
- Keep each change small enough to review and explain. Separate formatting-only edits from logic changes.
- Do not copy third-party code or assets without preserving their license and provenance.
- Review the complete diff for unintended file changes, permission changes, generated artifacts and unsupported claims.
- CI may build and test a proposal. It must not approve or merge its own changes or bypass branch protection.

The goal is not maximum code volume. The goal is a boot path and system whose behavior can be explained, reproduced and checked.

## Ivan-VHS naming

Apply the [Ivan-VHS Naming Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_NAMING_STANDARD_V1.md) to code and repository structure. For each candidate rename, record A/B/C alternatives, the selected name, rationale, semantic invariant, compatibility impact, affected callers and verification. Preserve established language idioms, domain terminology, public contracts and repository-specific boundaries; do not rename for decoration.
## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- DAK is the desktop operating-system product; DAK ANTHEM is the mobile operating-system product. This repository owns both products' OS-specific architecture, source code, policy contracts, tests, documentation, integrations and release evidence, regardless of implementation language.
- Reaper is a programming language and toolchain. Its repository owns the language specification, compiler, runtime, standard library, IDE/LSP/DAP and general developer tooling only. DAK may and should store OS-specific `.rpr` source in this repository; that source remains owned by DAK. Do not implement or move DAK or DAK ANTHEM operating-system subsystems into the Reaper repository.
- Pytyliki provides bounded native mechanisms, target-specific operations, processor/host supervision and low-level execution services. The DAK repository owns their DAK and DAK ANTHEM operating-system integration and policy.
- DAK engineering ownership is strict: Reaper supplies the language for portable policy and user-space orchestration; Pytyliki supplies qualified native mechanisms; this repository owns the DAK and DAK ANTHEM architecture, system behavior, subsystem contracts and enforcement integration. Reaper policy must not bypass Pytyliki or DAK capability enforcement.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Inspection and ingestion never auto-run imported source. An operator may separately launch user-mode foreign-language code as a child process through an explicitly selected, locally installed matching toolchain and a qualified supervisor with resource limits; this external-process path does not require a Reaper language adapter. A versioned adapter, semantic/source-map bridge and conformance evidence remain required for semantic import, IR lowering, cross-language calls or in-process execution.
- A language catalogue entry, syntax parser, installed compiler or metadata validation does not by itself establish DAK-native or integrated execution support. External-process execution, semantic integration and native DAK execution are separate capabilities with separate evidence.
- Preserve public interfaces, ABI, file formats, numeric semantics, resource bounds, provenance and existing evidence. Any migration must be incremental and independently verifiable.

## Ivan-VHS Engineering Operating Profile (2026-12-04)

This section translates the owner's durable engineering preferences into repository behavior. It supplements—not replaces—this repository's architecture, safety policy, language profile, contribution guide, and release gates. Local contracts take precedence whenever a general ecosystem ambition conflicts with verified repository reality.

### Design intent

- Think in systems and interfaces: optimize the whole ecosystem while keeping each repository a bounded, independently testable component.
- Favor depth, precision, craftsmanship, useful originality and durable capability over superficial feature count, code volume, branding changes or inflated claims.
- Treat ambitious goals as a sequence of small, complete vertical slices. Every slice must have a concrete user/developer outcome, an owner, explicit inputs/outputs, a contract and an executable acceptance check.
- Preserve context without bloating it: maintain concise architecture maps, decision records, current-state/evidence ledgers and next-action notes. Read the smallest authoritative sources needed for the task; do not reconstruct architecture from stale chat or assumptions.
- Prefer automation, reproducible tooling, strong diagnostics, tests and documentation that reduce future cognitive load and make progress inspectable.

### Execution and prioritization

1. Inspect the real repository, working state, ownership map, dependency graph, contracts, tests and CI before editing.
2. Rank work by user value, risk reduction, dependency leverage, maintainability and evidence—not by novelty or apparent size.
3. Make the smallest semantically complete change that advances the larger roadmap. Avoid unrelated refactors, speculative frameworks and parallel edits to shared contracts.
4. Complete a vertical slice end-to-end where feasible: implementation, negative/boundary tests, integration, docs and automated verification.
5. When a broader capability is not yet supportable, implement and verify the strongest bounded slice; document the precise gap and next dependency rather than simulating completion.
6. Use parallel contributors only for genuinely independent work with frozen interfaces, separate file ownership and an integration test. The coordinator owns contract reconciliation and final verification.
7. Repair failures by root cause. After repeated attempts reveal an external or architectural blocker, stop looping, preserve logs and report the reproducible blocker and recovery path.

### Quality and completion invariants

- Every change must preserve or improve architectural clarity, reliability, security, reproducibility, modularity or developer efficiency; explain the trade-off when it cannot.
- Keep public API/ABI, syscall, file-format, numerical, timing and hardware contracts versioned and regression-tested.
- Distinguish implemented, tested, experimental, simulated, host-dependent and planned capabilities. Never infer production readiness from a manifest, mock, UI preview or successful metadata check.
- No fake tests, empty handlers, unverified success claims, silent error swallowing, needless mass renames or generated-file edits without updating their source of truth.
- Keep user data and existing repository changes safe; review the full diff and verify the resulting branch/PR/CI state before reporting.
- A task is complete only when its stated acceptance criteria pass or the remaining blocker is precisely documented with evidence, impact and a concrete next step.

### Ecosystem coherence

The ecosystem roadmap (DAK, Pytyliki, Kaskad, OPlague/Oplag, Reaper and Ventu/VentuSample) is a strategic direction, not proof that every proposed subsystem or product name is already implemented. Follow the checked-in federation, language profile, ADRs and repository-specific ownership as the current source of truth. Cross-repository changes require explicit versioned contracts, compatibility evidence and coordinated tests; do not force a migration merely to make repositories look uniform.

### Required completion note

Use the [VHS AutoForge Ecosystem Hardening Standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/AUTOFORGE_ECOSYSTEM_HARDENING_V1.md) as the cross-repository adoption map. Apply the DAK section only; DAK remains the owner of all OS-specific architecture and enforcement.

- Use lifecycle, checked-arithmetic and transactional-state rules for kernel resources, boot data, IPC, capabilities, storage, packages and drivers.
- Keep freestanding kernel, host tooling and user-space services separate. Host artifacts, browser previews and policy declarations are not kernel evidence.
- Keep device and privileged operations capability-gated, bounded, auditable and read-only in ordinary tests. Require recovery plans for writes.
- Extend existing boot, ABI, kernel and target workflows rather than adding a duplicate generic quality workflow.
- State the exact firmware, architecture, image and test path behind every boot or hardware claim.


## Every user message is a repository implementation task (mandatory)

Treat every incoming user message that expresses a requirement, correction, defect, feature, product decision, UX direction, or engineering feedback as work to be reflected in the relevant authoritative repository during the same task. Do not stop at acknowledgement, analysis, architecture commentary, a roadmap, or a proposed patch in chat.

- Convert feature requests into executable source and regression tests.
- Convert bug reports into reproduction, a regression test, a root-cause fix, and verification.
- Convert architecture and product decisions into enforceable contracts, implementation, and tests.
- Convert explanation/status requests into repository-side diagnostics, queries, validation or reporting code where a useful executable result is warranted.
- Keep documentation/configuration/CI tasks grounded in working scripts, schemas, tests or workflows. Never add decorative stubs merely to force a code change.
- Select the repository and module from the request and this repository's ownership boundaries. Preserve public APIs, ABI, formats, licenses, compatibility and product safety.
- Inspect before editing. Make focused, reviewable changes. Never overwrite unrelated work.
- Run the relevant checks; state exact changed files, commits/PRs, commands and real results. Never invent verification.
- If permissions, missing source or a genuine blocker prevents a repository change, provide the most useful grounded executable artifact and state the blocker explicitly. A chat-only acknowledgement is not task completion.

## Ivan-VHS portfolio identity (mandatory)

The canonical parent wordmark is exactly **Ivan-VHS**. Use the repository's `assets/ivan-vhs-brand.svg` lockup in authored public-facing portfolio surfaces and preserve the shared near-black `#090A0C`, signal-yellow `#FFD400`, warm-white `#F5F2E9`, and muted-grey `#A6A6A6` palette where the parent signature is shown.

- Keep this product's own name, visual symbol, audience, license, scope and maturity claims primary. Ivan-VHS is the portfolio/publisher endorsement, never a product rename.
- Use the exact spelling `Ivan-VHS` in authored UI, artwork, documentation and metadata intended for people.
- Keep `Ivan-VHS` unchanged in GitHub owner names, repository URLs, clone URLs, source provenance and other machine identifiers that require the account namespace.
- Do not introduce third-party vendor marks, assistant/provider names, or external product branding as this project's identity. Describe genuine protocol compatibility neutrally and retain accurate vendor setup/attribution where technically or legally required.
- Do not alter third-party licenses, notices, attribution, trademarks, SDK ownership, or copied/vendor assets in order to make the portfolio look self-authored.
- New product artwork must match the parent palette and engineering-grid language while retaining a distinct product-specific symbol and descriptor.

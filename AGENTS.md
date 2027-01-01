# DAK engineering agreement

DAK is built in small, verifiable layers in the DAK repository. Keep the implementation understandable to the next person who has to debug a failed boot, a damaged image or an unexpected device boundary.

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

- DAK is the operating-system product. The DAK repository owns its OS-specific architecture, source code, policy contracts, tests, documentation, integrations and release evidence, regardless of implementation language.
- Reaper is a programming language and toolchain. Its repository owns the language specification, compiler, runtime, standard library, IDE/LSP/DAP and general developer tooling only. DAK may and should store OS-specific `.rpr` source in this repository; that source remains owned by DAK. Do not implement or move DAK operating-system subsystems into the Reaper repository.
- Pytyliki provides bounded native mechanisms, target-specific operations, processor/host supervision and low-level execution services. The DAK repository owns their DAK operating-system integration and policy.
- DAK engineering ownership is strict: Reaper supplies the language for portable policy and user-space orchestration; Pytyliki supplies qualified native mechanisms; DAK owns the OS architecture, system behavior, subsystem contracts and enforcement integration. Reaper policy must not bypass Pytyliki or DAK capability enforcement.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Inspection and ingestion never auto-run imported source. An operator may separately launch user-mode foreign-language code as a child process through an explicitly selected, locally installed matching toolchain and a qualified supervisor with resource limits; this external-process path does not require a Reaper language adapter. A versioned adapter, semantic/source-map bridge and conformance evidence remain required for semantic import, IR lowering, cross-language calls or in-process execution.
- A language catalogue entry, syntax parser, installed compiler or metadata validation does not by itself establish DAK-native or integrated execution support. External-process execution, semantic integration and native DAK execution are separate capabilities with separate evidence.
- Preserve public interfaces, ABI, file formats, numeric semantics, resource bounds, provenance and existing evidence. Any migration must be incremental and independently verifiable.

## Ivan-VHS Engineering Operating Profile (2026-12-04)

This section translates the owner's durable engineering preferences into repository behavior. It supplements—not replaces—this repository's architecture, safety policy, language profile, contribution guide, and release gates. Local contracts take precedence whenever a general ecosystem ambition conflicts with verified repository reality.

Choose one primary source language by actual artifact ownership, this repository's profile and the [VHS Language Work Router](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_WORK_ROUTER_V1.md). Reaper owns OS policy, service contracts and orchestration; Pytyliki owns qualified bounded native mechanisms; DAK owns all OS-specific integration and product behavior. Add other languages only when required by concrete changed source files, tests, adapters or build integration.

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

## Portfolio alignment v1

This repository participates in the Ivan-VHS portfolio under the [Reaper Ecosystem Repository Integration v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/ECOSYSTEM_REPOSITORY_INTEGRATION_V1.md) and the [machine-readable repository registry](https://github.com/Ivan-VHS/Reaper/blob/main/.architecture/ecosystem-repository-registry.v1.json).

Apply the shared [Ivan-VHS Code Style v1.1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_CODE_STYLE.md) together with this repository's existing language, domain, ABI, security and documentation standards. Local rules may refine the baseline but must not weaken it.

Preserve native languages, product ownership, public APIs, ABIs, serialized formats, deterministic behavior, resource limits and existing safety boundaries. Reaper source files, a binding manifest or a layout-only CI gate are not proof of runtime integration; use the repository's recorded maturity and promote it only with executed adapter-level evidence. Keep changes focused: no mass renaming, blanket formatting or third-language runtime/tooling introduced solely for uniformity.

## Standard-to-implementation closure (mandatory)

Apply the [Continuity Doctrine v1](docs/CONTINUITY_DOCTRINE_V1.md) and maintain the [Continuity Evidence Ledger](docs/CONTINUITY_EVIDENCE_LEDGER_V1.json). All controls **C001–C100** are mandatory within this repository's own product, platform and ownership boundaries.

For every control, connect the normative requirement to:
- the real, domain-owned implementation or an executable guard proving the surface is intentionally absent;
- positive, negative, boundary and failure-path tests appropriate to that control;
- the exact command and CI workflow that execute those checks;
- the latest verified revision and concrete remaining work.

Candidate file paths, documentation, manifests, screenshots and unexecuted commands are not implementation evidence. Keep a control `planned` or `blocked` until its executable path exists. Use `partial` only for a real bounded implementation with an assigned check and explicit limitation. Use `implemented` only when the implementation and its verification have actually passed for the recorded scope.

The continuity audit validates ledger structure and evidence references; its passing result does **not** certify all 100 controls. Do not promote statuses to make the report look complete.

Run locally:

```sh
node --check tools/validate_continuity_doctrine.mjs
node tools/validate_continuity_doctrine.mjs --self-test
node tools/validate_continuity_doctrine.mjs
```



## Reaper-mandated execution authority v1 (mandatory)

- Reaper is the only admission, policy and dispatch authority for executable foreign-language layers in this repository. Do not directly launch a foreign interpreter, shell, language CLI, plugin or child program outside a verified Reaper dispatch path.
- Foreign-language execution is default-deny. Enable an adapter only after a Reaper dispatcher, bounded frontend, semantic bridge, typed-IR verifier, backend, source maps, differential conformance, explicit capability, operator approval and resource limits are all present and tested.
- The universal foreign dispatcher is not qualified. Keep foreign execution blocked; never use a raw interpreter or shell as a fallback. A catalogue entry, .rpr wrapper or parser check is not execution evidence.
- Reaper owns application/domain policy and orchestration. Preserve this repository's declared native boundary (C11 kernel, boot and driver interfaces; C++20/Qt native desktop and system services); native code is allowed only behind a versioned ABI, reviewed adapter and Reaper admission. Do not rewrite qualified native mechanisms merely for language uniformity.
- Preserve JSON/YAML/Markdown/HTML/CSS/SQL/Dockerfile and other interchange artifacts as data or target descriptors. Reaper owns applicable validation, query contracts, generation and orchestration, not destructive extension renaming.
- Keep legacy sources until positive, negative, malformed-input, boundary and differential parity evidence passes. See [Reaper-mandated execution authority](docs/REAPER_MANDATORY_EXECUTION_V1.md) and its executable policy/tests.

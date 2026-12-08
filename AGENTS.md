# DAK engineering agreement

DAK is built in small, verifiable layers. Keep the implementation understandable to the next person who has to debug a failed boot, a damaged image or an unexpected device boundary.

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

## Architectural naming

Apply [Infernal Style naming standard](docs/INFERNAL_NAMING_STANDARD.md) to code and repository structure. For every candidate rename, record the A/B/C alternatives, selected name, rationale, compatibility impact and verification. Preserve established language conventions, public contracts and repository-specific boundaries; do not rename for decoration.

## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- DAK owns the operating system as a product and repository: all DAK-specific OS architecture, source code, policy contracts, tests, documentation, integrations and release evidence belong here, regardless of implementation language.
- Reaper is a programming language and toolchain. Its repository owns the language specification, compiler, runtime, standard library, IDE/LSP/DAP and general developer tooling only. DAK may and should store OS-specific `.rpr` source in this repository; that source remains owned by DAK. Do not implement or move DAK OS subsystems into the Reaper repository.
- Pytyliki provides bounded native mechanisms, target-specific operations, processor/host supervision and low-level execution services. DAK owns their operating-system integration and policy.
- DAK routing is strict: Reaper supplies the language for portable policy and user-space orchestration; Pytyliki supplies qualified native mechanisms; DAK owns the OS architecture, system behavior, subsystem contracts and enforcement integration. Reaper policy must not bypass Pytyliki or DAK capability enforcement.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Imported or newly registered foreign-language code is inspect-only until a versioned adapter, compatible runtime, source-map/diagnostic bridge, conformance suite, sandbox and explicit capability policy are verified.
- A language catalogue entry, syntax parser, installed compiler or successful metadata validation does not by itself establish executable support.
- Preserve public interfaces, ABI, file formats, numeric semantics, resource bounds, provenance and existing evidence. Any migration must be incremental and independently verifiable.

## C + GitHub Languages implementation rule

For every programming task that changes executable source code, include a meaningful C implementation anchor in a changed `.c` file and regression tests. Preserve the C standard declared by the target and keep freestanding kernel code separate from hosted utilities. The C component must implement real behavior or a real native boundary; empty stubs and duplicated domain logic are not acceptable.

Choose one primary source language by actual artifact ownership, this repository's profile and the [VHS Language Work Router](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_WORK_ROUTER_V1.md). Reaper owns OS policy, service contracts and orchestration; Pytyliki owns qualified bounded native mechanisms; DAK owns all OS-specific integration and product behavior. Add other languages only when required by concrete changed source files, tests, adapters or build integration.

Consult GitHub's repository Languages API at `https://api.github.com/repos/Ivan-VHS/DAK/languages` as a current Linguist inventory. Byte counts are not module ownership or proof of toolchain/runtime support. Record the selected languages and rationale in `.vhs/tasks/<task-id>.json` for code changes. Documentation, schemas, configuration and static-data-only tasks are exempt and must not receive dummy C files.

## NEXT-10 Development Forecast (mandatory)

For every non-trivial coding, architecture, debugging, migration, research-tooling or release task, follow [NEXT-10 Development Forecast](NEXT10_DEVELOPMENT_FORECAST.md). Before writing, forecast ten evidence-backed, project-specific next stages; execute only ready work; refresh the rolling horizon after discoveries and milestones. Track dependencies, acceptance gates, confidence, risks and Known/Inferred/Unknown. Never present predictions as completed work or fabricate verification. Preserve this repository's existing domain, language, architecture and safety rules.

## NEXT-10 is an execution loop, not a prediction-only plan

For every requested substantial task, immediately execute the first ready forecast stage, verify it, inspect the resulting repository state, regenerate the next ten stages, and execute the newly ready work. Repeat this cycle in the same task until the requested outcome is delivered or a genuine blocker / safety boundary / execution limit is reached. Do not stop after writing a forecast or after one stage merely because the horizon was refreshed. Implement predicted work, run checks, repair failures and reforecast from evidence. Report implementation and verification truthfully. Ordinary reversible repo edits are within the user's requested work; destructive, release, deployment, publishing, credential-sensitive or risky hardware actions still require appropriate approval.

## Quality, clarity and system integrity

Apply [Quality and Clarity Assurance](docs/QUALITY_AND_CLARITY_ASSURANCE.md) across boot, kernel, memory, IPC, drivers, system images, services and MORA UI. Preserve ABI and boot contracts, validate hostile boundaries and resource limits, and test visual clarity against named display profiles. Keep host-side checks read-only by default. Treat the proposed diagnostic operation names as candidates until supported by a real subsystem contract and regression tests.

## AutoForge OS and kernel hardening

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

## Ivan=VHS portfolio identity (mandatory)

The canonical parent wordmark is exactly **Ivan=VHS**. Use the repository's `assets/ivan-vhs-brand.svg` lockup in authored public-facing portfolio surfaces and preserve the shared near-black `#090A0C`, signal-yellow `#FFD400`, warm-white `#F5F2E9`, and muted-grey `#A6A6A6` palette where the parent signature is shown.

- Keep this product's own name, visual symbol, audience, license, scope and maturity claims primary. Ivan=VHS is the portfolio/publisher endorsement, never a product rename.
- Use the exact spelling `Ivan=VHS` in authored UI, artwork, documentation and metadata intended for people.
- Keep `Ivan-VHS` unchanged in GitHub owner names, repository URLs, clone URLs, source provenance and other machine identifiers that require the account namespace.
- Do not introduce third-party vendor marks, assistant/provider names, or external product branding as this project's identity. Describe genuine protocol compatibility neutrally and retain accurate vendor setup/attribution where technically or legally required.
- Do not alter third-party licenses, notices, attribution, trademarks, SDK ownership, or copied/vendor assets in order to make the portfolio look self-authored.
- New product artwork must match the parent palette and engineering-grid language while retaining a distinct product-specific symbol and descriptor.

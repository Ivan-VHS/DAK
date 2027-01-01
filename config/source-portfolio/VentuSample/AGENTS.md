# Repository-wide coding agreement

Write code that reads like careful, idiomatic work maintained by a person.

- Choose names that explain a value's role and a function's responsibility.
- Prefer direct control flow and small, cohesive functions over clever compression.
- Add an abstraction only when it removes real duplication or gives a concept a clear home.
- Keep comments for intent, constraints, trade-offs, and non-obvious decisions; do not narrate each line.
- Keep error handling explicit and close to the operation that can fail.
- Follow the conventions of the surrounding module instead of imposing a broad rewrite.
- Preserve observable behavior, public APIs, ABI, serialized formats, ordering, timing, numeric precision, threading, and UI behavior unless a task explicitly requires a change.
- Inspect callers and tests before changing a function or data shape.
- Do not mass-rename symbols, split files, or introduce generic frameworks merely to make code look different.
- Do not hand-edit generated, vendored, or fixture files unless their source of truth is also updated.
- Make focused changes, review the complete diff, and run the narrowest relevant tests plus the project test suite when practical.
- Format changed files with the repository's formatter; apply repository-wide formatting only in reviewed batches with a clean baseline and test coverage.

See `docs/HUMAN_CODE_STYLE.md` for the repository's full style and safety rules.

## Reaper + Pytyliki-only target

Apply [Infernal Style naming standard](docs/INFERNAL_NAMING_STANDARD.md) to code and repository structure. For every candidate rename, record the A/B/C alternatives, selected name, rationale, compatibility impact and verification. Preserve established language conventions, public contracts and repository-specific boundaries; do not rename for decoration.

## VHS three-workstream routing (mandatory)

Use the [VHS Language Work Router v1.1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_WORK_ROUTER_V1.md), central registry and this repository's `.vhs/workstream-map.v1.json` before every non-trivial task. Validate the local map with `.vhs/workstream-map.v1.schema.json`.

- The three workstreams are Language Engineering, Hardware & Native Engineering, and Domain & Integration Engineering. Every task has exactly one primary workstream, repository and language track.
- **Ventu** is the syntax-oriented language track. Its current `.vnt` profile specifies deterministic typed audio graphs and source rules, but the lexer/parser/runtime are not shipped; prioritize those foundational frontend stages before claiming an executable VENTU compiler.
- Keep **Ventu Audio Script (.vas)** as a separate bounded offline-DSP companion DSL. **Sonic Language** is descriptive metadata only and must not silently lower into renderer commands.
- A broad “улучшить железо” request routes to Pytyliki for generic CPU, memory, ISA, ABI and native mechanisms—not to VentuSample.
- VentuSample owns audio-domain algorithms, graph semantics, presets and deterministic offline rendering. Preserve the current C++20/C11 DSP sources until a Pytyliki replacement demonstrates numerical, audio, performance and output parity through an explicit ABI.
- Reaper owns general product policy and orchestration; Oplag is the cloud-oriented language track; OPlague's OPL is read-only device/driver inspection; Ynifed owns decision-context history.
- Do not introduce live hardware audio, driver, real-time DAW, VST/AU hosting or background capture through a generic “hardware” task. Preserve offline-render, pack and signal-integrity contracts.
## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- Reaper is the canonical language for new general product logic, domain policy, applications, workflow orchestration and canonical tests.
- Pytyliki is the canonical language for bounded native mechanisms, target-specific operations, native host supervision and low-level execution services.
- VentuSample remains an offline audio/DSP product. Reaper owns project, preset, genre and render orchestration; Pytyliki is the target for new shared native mechanisms. Preserve the current C++20 DSP implementation as the manifest-declared domain exception until a verified Pytyliki replacement passes numerical, audio and output-parity gates.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Imported or newly registered foreign-language code is inspect-only until a versioned adapter, compatible runtime, source-map/diagnostic bridge, conformance suite, sandbox and explicit capability policy are verified.
- A language catalogue entry, syntax parser, installed compiler or successful metadata validation does not by itself establish executable support.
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

Apply [Quality and Clarity Assurance](docs/QUALITY_AND_CLARITY_ASSURANCE.md) to project/preset handling, DSP, import/export, rendering, waveform display and user-facing documentation. Preserve the declared C++20 DSP exception until a replacement passes numerical, audio and output-parity evidence. Verify signal metrics against named fixtures and tolerances; distinguish previews from final renders.

## AutoForge offline audio hardening

Use the [VHS AutoForge Ecosystem Hardening Standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/AUTOFORGE_ECOSYSTEM_HARDENING_V1.md) as the cross-repository adoption map. Apply the VentuSample section only.

- Preserve the offline-rendering boundary. Do not imply real-time hosting, VST/AU support or hardware-driver behavior without a separately designed and verified subsystem.
- Validate PCM dimensions, sample/frame counts, channels, sample rates and byte arithmetic before allocation, parsing or copying.
- Make DSP graph constraints and render identity explicit; retain golden audio vectors and deterministic pack/export verification.
- Preserve the declared C++20 DSP exception until a Pytyliki replacement passes numerical, audio, performance and output-parity gates.

## Portfolio alignment v1

This repository participates in the Ivan-VHS portfolio under the [Reaper Ecosystem Repository Integration v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/ECOSYSTEM_REPOSITORY_INTEGRATION_V1.md) and the [machine-readable repository registry](https://github.com/Ivan-VHS/Reaper/blob/main/.architecture/ecosystem-repository-registry.v1.json).

Apply the shared [Ivan-VHS Code Style v1.1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_CODE_STYLE.md) together with this repository's existing language, domain, ABI, security and documentation standards. Local rules may refine the baseline but must not weaken it.

Preserve native languages, product ownership, public APIs, ABIs, serialized formats, deterministic behavior, resource limits and existing safety boundaries. Reaper source files, a binding manifest or a layout-only CI gate are not proof of runtime integration; use the repository's recorded maturity and promote it only with executed adapter-level evidence. Keep changes focused: no mass renaming, blanket formatting or third-language runtime/tooling introduced solely for uniformity.

## Continuity doctrine (mandatory)

The [Continuity Doctrine v1](docs/CONTINUITY_DOCTRINE_V1.md) is normative for this repository. **C001–C100 are mandatory**: every control must remain truthfully classified in the evidence ledger, and a control may be marked partial or implemented only when an assigned executable check and supporting evidence exist. Planned status is not implementation evidence.

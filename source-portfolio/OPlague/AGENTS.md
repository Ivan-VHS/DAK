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

- Classify each task into Language Engineering, Hardware & Native Engineering, or Domain & Integration Engineering; name one primary owner.
- OPlague is primary for OPL/OPLAG language work, device/driver evidence, and explicitly approved Windows PnP and Driver Store lifecycle transactions. Keep OPL `.opl` and OPLAG `.oplag` distinct until a versioned migration says otherwise.
- A broad “улучшить железо” implementation request routes first to Pytyliki. OPlague joins only when read-only inventory, package metadata, device-ID candidates or evidence reports are part of the task.
- Reaper owns cross-project policy and workflow semantics; Pytyliki owns bounded generic native mechanisms; VentuSample owns offline audio/DSP; Ynifed records decisions and provenance.
- Never let OPL/OPLAG language adapters or imported package payloads perform host writes. Windows device/driver changes may only pass through oplague/device_management.py and its dedicated UI: exact target, fresh evidence, expiring plan, typed confirmation, already elevated session, native C request guard, allowlisted PnPUtil argument vector, post-state verification and audit. Do not use /force for removal or weaken signature enforcement. Do not turn a metadata match into compatibility certification.
- Use registry paths as discovery hints, not relocation instructions. Preserve parser bounds, provenance, the separation between inspection and authorized transactions, and current maturity labels.

## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- Reaper is the canonical language for new general product logic, domain policy, applications, workflow orchestration and canonical tests.
- Pytyliki is the canonical language for bounded native mechanisms, target-specific operations, native host supervision and low-level execution services.
- OPlague owns device/driver evidence and its guarded Windows PnP/Driver Store transaction surface. Reaper owns cross-project admission policy and orchestration; Pytyliki owns bounded generic native mechanisms. OPL/OPLAG programs remain declarative inspection/manifest surfaces and cannot invoke arbitrary driver writes.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Imported or newly registered foreign-language code may be launched as a separate process through an explicitly selected, installed matching toolchain when a qualified supervisor enforces isolation and resource limits. A versioned adapter, semantic bridge, source maps/diagnostics and conformance evidence are required for semantic import, lowering or in-process execution; their absence must not be described as a blanket ban on external execution.
- A language catalogue entry, syntax parser or metadata validation does not establish OPlague-native or integrated execution support. Report external-process execution and language-adapter integration as distinct capabilities, backed by actual runtime and test evidence.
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

Apply [Quality and Clarity Assurance](docs/QUALITY_AND_CLARITY_ASSURANCE.md) to inspection, package evidence, identity reconciliation and all operator-facing diagnostics. Preserve non-mutating inspection, distinguish fact from inference and report unknown evidence explicitly. Any driver/device mutation must be broker-mediated, explicitly approved, journaled and recoverable; firmware writes remain outside this driver lifecycle.

## AutoForge inspection and transaction hardening

- Every change must preserve or improve architectural clarity, reliability, security, reproducibility, modularity or developer efficiency; explain the trade-off when it cannot.
- Keep public API/ABI, syscall, file-format, numerical, timing and hardware contracts versioned and regression-tested.
- Distinguish implemented, tested, experimental, simulated, host-dependent and planned capabilities. Never infer production readiness from a manifest, mock, UI preview or successful metadata check.
- No fake tests, empty handlers, unverified success claims, silent error swallowing, needless mass renames or generated-file edits without updating their source of truth.
- Keep user data and existing repository changes safe; review the full diff and verify the resulting branch/PR/CI state before reporting.
- A task is complete only when its stated acceptance criteria pass or the remaining blocker is precisely documented with evidence, impact and a concrete next step.

- Keep parsers, language adapters and quality automation non-mutating. Only the dedicated Windows transaction service may invoke the allowlisted PnPUtil actions behind explicit approval and recovery checks; no firmware or arbitrary host-configuration writes.
- Treat package and device inputs as hostile. Bound archive expansion, entry count, paths, offsets, recursion, file size and integer arithmetic before parsing or copying.
- Preserve source provenance and deterministic fingerprints. Unknown telemetry remains unknown; hardware-ID matches remain candidates, not certification.
- Distinguish offline cross-platform parsing from Windows-only live inventory and test each boundary independently.

## Portfolio alignment v1

This repository participates in the Ivan-VHS portfolio under the [Reaper Ecosystem Repository Integration v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/ECOSYSTEM_REPOSITORY_INTEGRATION_V1.md) and the [machine-readable repository registry](https://github.com/Ivan-VHS/Reaper/blob/main/.architecture/ecosystem-repository-registry.v1.json).

Apply the shared [Ivan-VHS Code Style v1.1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_CODE_STYLE.md) together with this repository's existing language, domain, ABI, security and documentation standards. Local rules may refine the baseline but must not weaken it.

Preserve native languages, product ownership, public APIs, ABIs, serialized formats, deterministic behavior, resource limits and existing safety boundaries. Reaper source files, a binding manifest or a layout-only CI gate are not proof of runtime integration; use the repository's recorded maturity and promote it only with executed adapter-level evidence. Keep changes focused: no mass renaming, blanket formatting or third-language runtime/tooling introduced solely for uniformity.

## Continuity doctrine (mandatory)

The [Continuity Doctrine v1](docs/CONTINUITY_DOCTRINE_V1.md) is normative for this repository. **C001–C100 are mandatory**. Keep each control's evidence status truthful; a planned control is not implemented evidence, and partial or implemented status requires an assigned executable verification and traceable evidence.

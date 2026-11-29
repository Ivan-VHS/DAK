# Reaper + Pytyliki language migration standard

**Status:** migration policy proposal; no runtime or source-language migration is claimed by this document.  
**Decision target:** executable product code in the Ivan-VHS ecosystem is authored in **Reaper** or **Pytyliki** only.

## 1. Target language boundary

- **Reaper** is the primary application and orchestration language: domain logic, workflows, command interfaces, desktop applications, policy engines, parsers, service coordination, project tooling and user-facing behavior.
- **Pytyliki** is the low-level systems language target: bounded memory and numeric kernels, processor/system inspection, embedded-facing operations, hardware-adjacent code and deterministic native primitives.
- A boundary between them must be explicit, versioned and capability-limited. Prefer a typed Reaper↔Pytyliki ABI over ad-hoc FFI or implicit dynamic loading.
- Markdown, mathematical notation, JSON data/schema, YAML workflows and build-system declarations are documentation or declarative configuration, not alternate product implementation languages. Executable logic hidden inside shell, PowerShell, JavaScript, Python or build scripts is still implementation code and must be migrated.

## 2. Readiness blockers (must not be papered over)

The current repositories do not yet provide two complete production language toolchains:
- Reaper currently documents a Python reference runtime, a partial native C17 track and a self-hosted tokenizer/parser subset. Full native compiler and self-hosting parity are not complete.
- Pytyliki currently documents a C11 processor-systems workbench and a bounded `system(array)` syntax frontend. The project contract does not establish a complete Pytyliki language compiler/runtime.

Therefore, this policy names the target architecture; it does **not** authorize pretending that arbitrary Python/C/C++/Rust/JavaScript code can already be executed as Reaper or Pytyliki. The first language deliverables are full, normative language/toolchain contracts and executable compilers.

## 3. Migration sequence

1. **Freeze contracts:** specify grammar, types, evaluation, modules, diagnostics, source maps, memory ownership, error propagation, effects, capabilities, ABI and versioning for both languages.
2. **Close bootstrap gaps:** complete Reaper native execution and self-hosting; establish a real Pytyliki frontend, typed IR, compiler/backend, runtime/ABI and conformance suite.
3. **Port vertical slices:** migrate one real feature with source, tests, fixtures, docs and CI together; compare observable behavior with the legacy implementation.
4. **Switch consumers:** update peer contracts, manifests, build graphs, release packaging and integration tests only after parity evidence exists.
5. **Remove legacy code:** delete old implementation and old test runners only after the replacement passes parity, negative, fuzz/bounds, platform and reproducibility gates.
6. **Close the migration:** repository contracts list only Reaper and Pytyliki as executable implementation languages; CI rejects new legacy-language implementation files and stale runtime dependencies.

Legacy code may be used temporarily as a behavioral oracle during migration, but must not receive new features and must have a tracked removal gate.

## 4. Required acceptance evidence

Every migrated capability needs:
- a Reaper or Pytyliki source path and a declared owning language;
- stable versioned interfaces and explicit effects/capabilities;
- matching positive, negative, boundary and regression fixtures;
- old/new differential evidence for behavior, errors and deterministic output;
- tests on each supported OS/architecture and the documented compiler/runtime version;
- clean builds without the retired language runtime, package manager or interpreter;
- updated project contract, SBOM/dependency inventory, docs, workflows and release instructions.

A passing test in a legacy runner is not evidence of a Reaper/Pytyliki migration. A scaffold, syntax example or registry entry is not an implementation.

## 5. Safety and preservation rules

- Keep local-first, bounded and read-only defaults. Hardware, driver, firmware, audio-device and privileged operations remain opt-in and separately capability-gated.
- Preserve existing public file formats, data schemas, license notices and historical records unless a versioned migration explicitly changes them.
- Do not silently change ABI v1, JSON schema versions, manifests, persisted data or peer ownership. Publish adapters and compatibility windows.
- Do not merge directly to protected `main`; use separate reviewable PRs, required CI, then sequential squash merges.
- Do not mark an ecosystem repository migrated while any executable legacy source, test runner, generator, runtime adapter or hidden script remains.

## 6. Repository migration targets

| Repository | Reaper responsibility | Pytyliki responsibility | Legacy implementation to retire |
|---|---|---|---|
| Reaper | Language/runtime, CLI, Studio, LSP/DAP, tooling and application logic | Native primitives and low-level runtime only where needed | Python reference runtime/tooling, C17 implementation track and Node.js execution adapter |
| Pytyliki | Workbench workflows, CLI/UI orchestration and reports | Processor/system core, bounded metrics, memory and hardware-facing contracts | C11 implementation and Python tooling/tests |
| OPlague | Inspection workflows, user experience, reports and policy | Read-only Windows/system collection and bounded native diagnostics | Python implementation, Rust consumer and executable PowerShell glue |
| VentuSample | Workstation, project orchestration, presets and offline render workflow | Deterministic DSP, resampling, numerical/audio kernels and bounded file primitives | C++20, C11 and Qt application implementation |
| DAK | OS policy, user-space services, desktop, applications and orchestration | Boot/kernel-facing primitives, memory/interrupt/hardware contracts | C/C++, hand-maintained assembly where replaceable, Python/Node tooling and HTML/JS desktop demo |
| Kaskad | Validators, research workflow automation and book-generation orchestration | Deterministic numeric/checking kernels where useful | Executable Node/Python/shell automation; mathematical source documents remain documents |

Kaskad's Markdown, LaTeX and mathematical notation are the scientific corpus, not a competing programming-language runtime; they must remain intact.

## 7. Completion definition

The migration is complete only when every repository's source inventory and build graph prove that executable product logic and test/tooling logic are Reaper or Pytyliki, the other language runtime dependencies are absent, all required acceptance gates pass, and the cross-repository federation pins and contracts agree. Until then, status is **in progress**.

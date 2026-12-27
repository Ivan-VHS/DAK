# VentuSample Backend Engineering Standard

**Canonical shared standard:** [DAK — Backend Engineering Standard v1.1](https://github.com/Ivan-VHS/DAK/blob/main/docs/BACKEND_ENGINEERING_STANDARD.md)
**Project profile:** [`.architecture/backend-engineering.v1.json`](../.architecture/backend-engineering.v1.json)
**Architecture authority:** [VentuSample Architecture and Audio Contract](ARCHITECTURE.md)
**Scope:** native C++20 offline audio/DSP engine, bounded asset processing, optional Qt desktop and an explicitly enabled Reaper adapter.

This file is the VentuSample-specific entry point. DAK owns the shared backend standard; this repository owns the audio-domain architecture and its implementation evidence. The common requirements are linked rather than copied.

## Audio backend ownership

- The renderer and DSP core are native C++20 and offline-first. Qt is a desktop adapter and must not become a dependency of DSP/core targets.
- Keep independent leaf modules and their directly owned tests. The budget planner, audio evidence contract and stochastic router remain independently linkable; the aggregate core preserves its documented consumer compatibility links.
- Reaper integration is optional and must remain isolated behind the explicitly configured bridge. The core renderer must not acquire an implicit Reaper runtime dependency.
- The C11 DSP compatibility kernels remain bounded low-level primitives. Higher-level audio policy, parameter validation, routing and session/workflow behavior remain owned by VentuSample.

## Determinism, numeric behavior and resource bounds

- Generation paths that use stochastic choices must take an explicit seed or seeded plan. For equal inputs and seed, preserve repeatable scheduling and metadata where the contract promises it.
- Numeric DSP behavior must state its precision, accumulation order and accepted tolerance. Do not promise bit-identical output across compilers/architectures unless the relevant golden and target matrix proves it.
- Audio buffers, WAV files, manifests, effect chains and plug-in handlers must obey the bounds and supported formats in `ARCHITECTURE.md` and their versioned schemas.
- Effect-chain transactions operate on a working buffer and publish to the caller buffer only after every effect succeeds. Error or cancellation must not expose a partially processed buffer.
- File writes must preserve the existing no-overwrite and bounded-import contracts. Diagnostics and manifests must not claim analysis features that are not implemented.

## Runtime boundary

- The current renderer is offline and scalar. Rendering may run on a worker thread, but no live audio callback, audio-device engine, VST3/AU host or always-on service is implied.
- The Qt desktop layer owns controls, dialogs, preferences and presentation; it must not own DSP semantics or perform long processing on the UI thread.
- Do not add a database, network backend, GPU requirement or distributed render coordinator without a separate product and threat/performance decision.

## Project-specific completion gates

1. Public audio values, units, parameter ranges, sample formats and manifest versions remain explicit and validated.
2. DSP modules have isolated interfaces and tests; the aggregate target is retained only for documented compatibility.
3. Stochastic behavior is reproducible under fixed seeds, and numeric comparisons use documented exactness/tolerance rules.
4. File and buffer processing is bounded and failure-atomic; partial results are not committed on failure.
5. Optional Reaper and Pytyliki boundaries remain explicit and do not leak into unrelated core modules.
6. Documentation, backend maturity, CMake target ownership and tests describe the same current implementation.

Use the common DAK standard for all other backend controls. Do not duplicate the shared document or convert the offline engine into a hosted or real-time service by implication.

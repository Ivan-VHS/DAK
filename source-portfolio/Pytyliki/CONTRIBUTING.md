# Contributing to Pytyliki

Pytyliki is a C11 processor-diagnostics and repeatable-measurement toolkit. Keep changes measurable, bounded and honest about which facts are detected, simulated, planned or described.

**Domain boundary:** VentuSample owns audio production, synthesis, effects, transformations, sample editing, rendering and production assets. Pytyliki currently retains only a bounded, synchronous, allocation-free, read-only C11 analyzer and profile comparator over caller-owned rendered float buffers (`pytyliki_audio_dsp`). This is not an audio-processing, WAV-decoding, synthesis, real-time playback or effect-hosting subsystem. Keep this residual analysis API isolated; do not expand it. Treat its removal or migration as a separate reviewed change, and describe the current CMake/CTest evidence accurately rather than claiming the module is already absent.

## Source of truth

- Native libraries, executables and CTest registration: `CMakeLists.txt`.
- Public C interface and ABI: versioned headers and ABI tests.
- Product scope, safety and quick start: `README.md` and focused contracts.
- Component ownership: `docs/ARCHITECTURE.md` and [ADRs](docs/adr/README.md).
- Mathematical contracts: [math index](math/README.md).

See [engineering governance v1](docs/ENGINEERING_GOVERNANCE_V1.md). Update the owner file first and synchronize documentation and CI in the same PR; do not duplicate toolchain versions in separate guides.

## Architecture decisions and mathematical traceability

Add or update an ADR when changing module ownership, platform capability, ABI, memory/resource contracts or a federation boundary. Use `@math-ref MATH-PYTYLIKI-<DOMAIN>-<NNN>` only for non-trivial algorithms. Link assumptions, domains, units, precision, bounds, the C11 owner/implementation and reference tests. Property-style fixtures are finite executable checks; they are not universal proofs or hardware qualification.

## Before opening a pull request

1. File an issue for a defect or substantial design change. Include the observed behaviour, host platform and a minimal reproduction.
2. Keep processor inspection read-only. Do not add implicit register writes, firmware changes, affinity changes, voltage or clock control.
3. Keep measurement workloads bounded; validate numeric ranges, allocation sizes, iteration counts and result provenance before processing.
4. Preserve the public C ABI unless the change explicitly versions it. Add a test for every new public contract.
5. Update English, Russian, Ukrainian and Simplified Chinese documentation when public behaviour changes.

## Local verification

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
python scripts/validate_errors.py
```

For memory-safety-sensitive changes, also use the repository sanitizer configuration where supported.

## Pull request expectations

Explain the user-visible result, compatibility impact, resource bounds and evidence for performance claims. Include CLI output or a screenshot when useful. Do not describe a roadmap item as implemented until code and tests are present. Maintainers decide issue closure after review.
## Shared report format

Use the versioned [report envelope](docs/REPORT_ENVELOPE.md) when a change produces structured implementation or verification evidence. A human-readable change report should identify: scope and status; repository revision; host/toolchain; exact commands and results; source/schema/test links; measured limits and exclusions; unresolved failures; and rollback or data-recovery steps where relevant. Never substitute an unverified summary for the actual output or artifact.


## Security

Do not include private hardware identifiers, secrets or personal machine data in fixtures. See [SECURITY.md](SECURITY.md) for the repository security policy.

## Independent approval

All non-trivial changes follow [the PNO independent approval protocol](docs/INDEPENDENT_APPROVAL_PROTOCOL.md). An automated CI pass is not independent approval. Reviews count only when they attest the exact current head commit, disclose conflicts and identify the inspected evidence. High-assurance paths require two independent approvals and at least one passed independent verification.

## Approval, budget and language policy

Follow [APPROVAL_BUDGET_LANGUAGE_POLICY_V1](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md). C/C++/C# selection is module- and target-driven; keep current public ABI and ownership contracts. Non-zero spending remains disallowed until financial thresholds are explicitly configured. A green CI run is not independent approval.

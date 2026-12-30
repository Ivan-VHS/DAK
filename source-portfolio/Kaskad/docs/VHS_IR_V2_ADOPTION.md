# VHS-IR v2 adoption — Kaskad

**Role:** mathematical language, symbolic models, bounded numerical execution and independent verification.  
**Current status:** source and research surfaces exist; mathematical-language execution through VHS-IR is a staged adapter project.

## Canonical contract

All executable cross-language modules target **VHS-IR v2**. Reaper owns its semantic contract; the machine schema is [v2 IR schema](https://github.com/Ivan-VHS/Reaper/blob/main/language-fabric/v2/ir.schema.json), and the normative design is [VHS-IR v2 — Unified Executable IR](https://github.com/Ivan-VHS/Reaper/blob/main/docs/VHS_IR_V2_UNIFIED_EXECUTION.md). The shared opcode and repository/language registries are maintained in the Reaper repository under `language-fabric/v2/`.

A repository adapter must preserve the source language's observable behavior, source-byte spans, type identity, evaluation order, errors, ownership/lifetime, effects, ABI and resource limits. An adapter is not complete because a parser accepts a file or because a source-language name appears in a manifest.

## Required adapter lifecycle

1. Identify the exact language, version, dialect, compiler/toolchain and source digest.
2. Parse using the language's authoritative frontend and retain UTF-8 byte source maps.
3. Build a typed semantic model; preserve the source language's runtime profile.
4. Lower only supported constructs into registered VHS-IR v2 operations.
5. Run structural, CFG/dominance, type, effects, ownership, exception, concurrency and target-ABI verification.
6. Execute through a qualified VHS VM or backend and compare against the authoritative language runtime.
7. Publish conformance evidence and the exact implemented feature matrix.

Unverified constructs must fail closed or stay outside the executable module. They must not be silently replaced with a similar-looking operation.

## Existing implementation anchors

- `src/` — native bounded computation and supporting APIs.
- `formal/` and `research/` — symbolic definitions, formal contracts and research records.
- `examples/` and `tests/` — source and verification fixtures.

## Kaskad responsibilities

- Lower executable mathematical expressions to typed scalar, vector, matrix, tensor and domain operations with explicit dimensions/units.
- Keep exact arithmetic, floating-point approximation, numerical estimation, simulation and proof results as different result kinds.
- Preserve symbolic expressions as typed IR values or registered extensions; do not silently evaluate or simplify beyond the declared algebraic assumptions.
- Attach numerical tolerances, rounding modes, precision and algorithm identifiers to operations whose results depend on them.
- Keep proof obligations and proof artifacts separate from ordinary executable instructions. A successful program run is not a proof, and a proof record is not a numeric result.

## Acceptance gates

Require unit/dimension checking, overflow and precision boundaries, deterministic fixtures, exact-vs-approximate comparisons, independent reference calculations and provenance for every proof/measurement claim. Unverified symbolic operators remain non-executable.

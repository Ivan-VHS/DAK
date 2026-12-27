# Pytyliki and Reaper migration

**Status:** language/toolchain prerequisite and migration specification; no C11 code has yet been ported.

## Target ownership

- Pytyliki becomes the low-level systems implementation language for processor inventory, bounded measurements, memory utilities, numerical kernels, target descriptors and explicitly capability-gated hardware-facing operations.
- Reaper owns the operator-facing workstation, command and workflow orchestration, source diagnostics UX, reports and ecosystem integrations.
- The Reaper↔Pytyliki boundary must be a typed, versioned ABI with explicit ownership, buffer lifetime, error and capability semantics.

## Current verified baseline

The current project contract declares C11, CMake and Python tooling. Delivered code includes the C11 processor/system core, bounded benchmarks, static source inspection, metrics, memory utilities and a C ABI v1. The `system(array)` frontend is a bounded syntax parser; it is not a general-purpose executable Pytyliki language.

## First prerequisite: Pytyliki language v1

Before translating the current C11 core, publish and implement:
1. normative grammar, tokenization and stable source spans;
2. module/import rules and deterministic compilation;
3. scalar, aggregate, pointer/view and result/error types;
4. ownership, aliasing, lifetime, alignment and overflow rules;
5. no-allocation regions and bounded allocator contracts;
6. explicit effects for host inspection, MMIO, DMA, IRQ and device operations;
7. canonical typed IR, diagnostics and stable serialization;
8. host compiler/backend, CLI and runnable conformance suite;
9. a versioned native ABI for Reaper consumers.

The current framed `system(array)` syntax should be preserved as a compatibility/domain construct only if it has a precise grammar and typed semantics. Framing punctuation must never imply privilege or hardware access.

## Migration sequence

1. Specify and implement Pytyliki language v1 and its native compiler.
2. Re-express the processor inventory, memory, metrics and bounded benchmark vertical slices in Pytyliki; compare results with the existing C11 implementation.
3. Move source inspection, project orchestration, reports and desktop workflows to Reaper.
4. Port the Python contract validators and test helpers to Reaper/Pytyliki.
5. Introduce a versioned Reaper↔Pytyliki ABI adapter; preserve current C ABI v1 only during a documented compatibility window.
6. Remove the C11 implementation and Python runtime/test dependencies only after deterministic differential tests and clean no-legacy builds pass.

## Safety invariants

- CPU and memory discovery remains read-only.
- Benchmarks remain bounded and report hardware-dependent measurements, not universal rankings.
- No scheduling, voltage, frequency, firmware, driver or device writes are introduced.
- MMIO/DMA/IRQ operations remain explicit, target-described and disabled unless a separately reviewed capability is supplied.
- No implicit native library loading; buffers remain caller-owned unless the new ABI states otherwise.

## Completion gate

The project is migrated only when Pytyliki is a complete, tested language/toolchain; Reaper owns the user-facing workflows; the project contract lists only Reaper and Pytyliki as executable implementation languages; all old C11/Python implementation and test paths are removed; and the full cross-platform CI passes without Python or C compiler runtimes.

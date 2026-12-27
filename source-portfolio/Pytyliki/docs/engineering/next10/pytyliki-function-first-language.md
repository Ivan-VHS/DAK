# NEXT-10 — Pytyliki function-first language evolution

**Task:** pytyliki-function-first-v1  
**Primary workstream:** Language Engineering  
**Primary language:** Pytyliki  
**Bootstrap anchor:** C11 bounded source frontend and regression suite  
**Baseline branch:** main (inspect at execution time; do not assume a pinned SHA)

## Outcome

Evolve Pytyliki into a source-function-centered low-level language whose memory, bits, checked arithmetic, strings, concurrency, I/O, telemetry and compile-time facilities have explicit types/effects and eventually qualified native implementations. The initial deliverable is a bounded, read-only source parser/type/effect checker and source-check CLI. It is not a compiler, interpreter, or production runtime.

## Known / inferred / unknown

- **Known:** The repository ships a C11 native core, KREMNIY declarative hardware subset, ABI layout helpers, memory primitives, checked division, portable atomics, TRACE and a cooperative single-thread backend runtime. The feature matrix explicitly says there is no complete Pytyliki source compiler or native object backend.
- **Known:** Pytyliki owns native mechanisms and source-level native language surfaces. Reaper owns general language policy/orchestration. KREMNIY stays the hardware/layout declaration profile.
- **Inferred:** A straight-line function frontend is the lowest-risk source-language entry point because it can verify signatures and effects without inventing control-flow or runtime semantics.
- **Unknown:** Exact future target matrix, native code-generation strategy, DABI64 lowering parity, runtime error ABI, and host adapter API compatibility. These require targeted prototypes and reference evidence.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Bounded function-first parser, stable type/effect/intrinsic IDs, compile-time constant descriptors and negative tests | C11 strict-warning compile; test valid/invalid source, bounds, call graph, type/effect rules | Keep scope straight-line and fixed-capacity; defer control flow | High | Implemented locally; verify CI on PR |
| 2 | Versioned syntax contract, source example, standalone checker CLI, feature matrix and NEXT-10 evidence | CTest CLI example passes; docs accurately separate frontend from compiler | Avoid claims of codegen or runtime support | High | In progress |
| 3 | Versioned runtime value and error ABI for source types/result carriers | API layout tests, ownership/lifetime contracts, exhaustive error tests | Do not commit to struct layout before DABI64 and host ABI review | Medium | Predicted |
| 4 | Host capability adapters for memory, I/O and telemetry | Read/write capability tests; no ambient authority; failure/short-I/O paths covered | Keep hardware/OS privileged operations out of the frontend | Medium | Predicted |
| 5 | Execute reference semantics for checked arithmetic, bits, strings and memory intrinsics | Golden vectors, malformed UTF-8, overflow, divide-by-zero, bounds, aliasing | Reuse existing tested C leaf mechanisms only through explicit adapters | Medium | Predicted |
| 6 | Atomic/concurrency binding and bounded task integration | Memory-order conformance, race/stress tests, thread sanitizer where supported | Keep cooperative scheduler distinct from parallel worker-pool claims | Medium | Predicted |
| 7 | Deterministic compile-time evaluator and generated-data provenance | Repeatable byte-for-byte output, fuel/output bounds, negative recursion/side-effect tests | Initially retain constexpr-only intrinsics; no arbitrary evaluation | Medium | Predicted |
| 8 | Canonical typed IR, source maps, independent verifier and stable diagnostics | IR round-trip/invariant tests; malformed AST rejection; stable source spans | Keep KREMNIY HIR separate; coordinate shared IR ownership with Reaper | Medium | Predicted |
| 9 | First native backend and object/relocation path for one qualified target | Compiler-produced object inspected with readelf/objdump; ABI fixture and executable parity | Do not treat the existing fixed ELF probe as compiler output | Low | Predicted |
| 10 | Cross-platform CI, sanitizer/fuzz corpus, ABI compatibility, docs and release gate | Linux GCC/Clang, Windows MSVC, sanitizer/fuzz, deterministic target artifacts; explicit conformance badge | Release only what every required target demonstrates | Medium | Predicted |

## Executed evidence for this revision

- GCC and Clang build the C11 frontend locally with -std=c11 -Wall -Wextra -Wpedantic -Werror.
- The unit suite passes under AddressSanitizer and UndefinedBehaviorSanitizer; Clang static analysis reports no findings.
- Tests cover the eight requested language domains, function-call/effect propagation, constant and dynamic atomic-order rejection, decoded string escapes, target-width usize, comptime restrictions, exact 64 KiB input bounds, and negative diagnostics.
- The 16-function example verifies 21 operations through the CLI without executing source functions.
- Full repository CMake/CTest and CI are not locally verified by the GitHub connector; obtain those results from the PR Actions run before merging.

## Reforecast trigger

After CI results or a runtime-ABI design review, refresh all ten slots from the observed result. Do not advance to the native backend until runtime value/error and capability contracts are accepted and the frontend AST remains stable.

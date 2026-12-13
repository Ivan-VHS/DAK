# Duck Polyglot Systems v1

**Repository:** Ivan-VHS/DAK  
**Canonical language:** Reaper  
**Canonical IR:** VHS-IR v2 (owned by Ivan-VHS/Reaper)  
**Target profile:** x86_64 / DABI64  
**Status:** bounded host-side intake and policy contracts; not a complete foreign-language compiler.

## Purpose

This workstream takes useful, safe subsets of HTML, SQL, JSON and Malbolge into Duck as explicit system-facing source formats. It does not translate four unrelated languages into the same semantics. Each source format retains its own model and lowers only through an adapter with an explicit semantic contract.

The kernel remains freestanding. Parsing and conversion live in user space; Reaper owns source policy, semantic admission and future lowering; VHS-IR v2 remains the canonical executable IR; Duck's DABI64/ELF64 backend is a separately qualified target.

## Source profiles

| Source | Duck system role | Current implementation | Explicit boundary |
|---|---|---|---|
| HTML | HTML Studio; declarative UI document intake for Mora | Bounded static markup scanner; tag nesting and a subset of active constructs are rejected | Not an HTML5 parser or a complete sanitizer; DOM-to-scene lowering and the rendering sanitizer remain separate gates |
| SQL | SQL Workbench; data-service query intake | Lexical single-SELECT admission and denylist for modifying/host-capable tokens | Not a SQL parser or query planner; dialect is unbound; no database connection or execution |
| JSON | JSON Forge; structured data/configuration intake | Bounded RFC 8259 syntax parser with UTF-8, nesting and token budgets | Does not yet produce a typed value tree or validate application schemas; duplicate-key behavior belongs to the schema layer |
| Malbolge | Malbolge Vault; source archive and provenance inspection | Printable alphabet and byte-budget intake only | No strict decoder, interpreter, VM, optimizer or native backend; execution is denied |

## Pipeline and ownership

1. Duck C11 intake receives a bounded byte buffer, rejects malformed encodings and applies format-specific structural gates.
2. Reaper .rpr policy declares each source profile, effects, requested capabilities and allowed admission stages.
3. A language-specific semantic adapter must preserve the source's observable semantics and byte-accurate source maps.
4. Adapters target the existing VHS-IR v2 contract, not a new Duck-only IR.
5. Reaper's IR verifier must qualify types, control flow, effects, ownership, exception behavior, resource budgets and target ABI.
6. Only verified IR may proceed to the separately qualified DABI64/ELF64 backend.
7. A native service, Mora panel or process is connected only after its real provider and capability boundary exist.

An IR candidate is not a verified module. The current C API labels a successfully inspected source as an intake candidate only; it does not synthesize a VHS-IR module.

## Native implementation

The C11 library is registered as dak_polyglot_intake in the root CMake build. It is a host-side target and is not linked into the freestanding kernel. Its ABI is exposed through include/dak/polyglot/intake.h.

Focused build:

    clang -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
      -I include native/polyglot/intake.c tests/test_polyglot_intake.c \
      -o build/polyglot-intake-tests
    ./build/polyglot-intake-tests

Root verification:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_ENABLE_SANITIZERS=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

Reaper policy verification:

    PYTHONPATH=projects/reaper python -m reaper --check policy/specs/runtime/polyglot_systems.rpr
    PYTHONPATH=projects/reaper python -m reaper --check policy/tests/polyglot_systems_tests.rpr
    PYTHONPATH=projects/reaper python -m reaper policy/tests/polyglot_systems_tests.rpr
    PYTHONPATH=projects/reaper python -m reaper --engine vm policy/tests/polyglot_systems_tests.rpr

## Security and authority

- Source inspection never executes imported code.
- SQL intake never sends a query to a database. A future provider must pin a dialect, use bound parameters, enforce read-only transactions and separately authorize the request.
- HTML is not safe to render merely because intake accepts it. A real parser and renderer sanitizer must run before display; remote assets and active browser behaviors are not admitted.
- JSON parsing does not imply schema validity. Duplicate keys and domain-specific validation need explicit policy.
- Malbolge stays inspect-only until a strict decoder, deterministic step-limited VM, sandbox and differential conformance corpus are available.
- Capability names are requested effects, not grants. Duck's capability broker must authorize every real operation.
- A source candidate is not proof of IR verification, code generation, process isolation or kernel execution.

## Maturity and next gates

Current evidence is limited to the C11 intake and focused host tests. The Reaper tree-walk and VM policy tests are wired into CI but must pass there before the policy contract is promoted. The full root CMake/CTest and repository checks must also run after the branch is built.

Next engineering gates, in order:

1. Record SHA-256 provenance and precise UTF-8 source-byte spans for every intake result.
2. Build the JSON value tree and bind versioned schemas to typed Reaper records.
3. Select a concrete SQL dialect and add an authoritative parser, typed relational algebra and query-plan verifier.
4. Replace the restricted HTML scanner with a standards-compliant parser and explicit DOM-to-Mora-scene lowering.
5. Add a strict Malbolge decoder and deterministic reference VM with bounded steps, memory and no ambient host effects.
6. Add a VHS-IR v2 producer and conformance tests for each supported subset.
7. Connect the verifier to Duck's DABI64/ELF64 backend, then qualify loader, ABI, runtime and isolation.
8. Implement the four Mora workbenches and user-space providers only after their actual service contracts are available.

No roadmap or catalogue entry alone may be used as evidence that a subsystem is running.

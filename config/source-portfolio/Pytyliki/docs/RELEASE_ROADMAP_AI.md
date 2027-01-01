# Pytyliki — executable release roadmap

This plan applies the ecosystem-wide finish-to-release workflow while preserving the repository's existing language, toolchain, and architecture agreements.

## Delivery sequence

1. **Baseline audit:** map compiler/frontend, AST/IR, type and semantic systems, runtime/VM, standard library, CLI, tests, build targets, open defects and existing release assets. Record observed state; do not infer completion from documentation.
2. **Language contract:** reconcile grammar, semantics, types, diagnostics, ABI/bytecode and compatibility policy. Add executable examples and positive, negative, malformed-input, boundary and deterministic tests for each contract.
3. **Compiler/runtime vertical slice:** choose one representative program and prove source → diagnostics → compile/execute → deterministic result across supported configurations. Close gaps in the actual path before broad feature expansion.
4. **Toolchain maturity:** finish CLI/REPL, module/package integration, debugger/profiler hooks and standard-library documentation according to current project scope. No placeholder behavior presented as complete.
5. **Performance and safety:** run reproducible benchmarks, fuzz parser/serialization boundaries, audit memory/resource handling and record regressions with rollback criteria.
6. **Ecosystem contracts:** publish versioned interfaces needed by Reaper, Oplag, Cascade and Dak; validate consumers with integration fixtures and compatibility tests.
7. **Release engineering:** clean builds, supported-platform CI, test reports, dependency/license audit, SBOM, reproducible artifacts, checksums, migration notes and release candidate.
8. **Public release gate:** verify install/use from a clean environment, tag only after all mandatory checks pass, publish release notes and known limitations.

## Definition of done

A milestone is done only when implementation, tests, integration, documentation and captured verification results exist. Report unrun checks honestly. Keep changes cohesive and avoid speculative rewrites.
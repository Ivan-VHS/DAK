# ADR-0002: Mathematical traceability and evidence

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** DAK computational and kernel mechanisms

## Context

Address arithmetic, page conservation, graph cycle checks and resource limits have mathematical preconditions. Treating every function as a theorem would add noise and conflate implementation with proof.

## Decision

Only non-trivial algorithms, numerical transformations and safety invariants receive a stable `@math-ref` linked to a specification in [math/](../../math/README.md) or a canonical specification in `docs/`. The record includes assumptions, preconditions, postconditions, units/precision, implementation owner and tests. Property-style tests exercise representative generated and boundary inputs; they do not replace proof or native validation.

## Consequences

The code-to-formula map is selective and auditable. UI glue, serialization boilerplate and simple getters do not require theorem identifiers. A changed formula requires corresponding implementation, fixture, tests and documentation updates.

## Verification

The exact kernel and boot tests remain authoritative for implementation claims. Mathematical statements are not promoted to universal claims by a finite test.

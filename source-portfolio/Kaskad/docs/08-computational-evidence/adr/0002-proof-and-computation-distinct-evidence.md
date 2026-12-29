# ADR-0002: Proof and computation are distinct evidence

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** reference vectors, tests, experiments and claim statuses

## Context

Finite test suites can catch implementation defects and exhaust a declared finite space, but they do not prove unrestricted mathematical statements unless the theorem itself is confined to that exact finite domain and the predicate matches.

## Decision

Maintain mathematical proof status, finite verification status, numerical/experimental observations and implementation status as separate values. Record domain, inputs, procedure, precision, version, checksums and exact CI revision for computational evidence.

## Consequences

A passing unit test, property-style test, benchmark, generated graph or CI workflow never changes a claim to theorem status automatically. Independent mathematical review remains a separate process.

## Verification

Every computational report identifies whether it is exhaustive, sampled, numerical or empirical and links the exact source and fixture.

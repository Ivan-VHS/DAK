# ADR-0001: Mathematics-first source of truth

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** mathematical documents, registries, code and generated outputs

## Context

Kaskad contains canonical theory documents, claim registries, reference vectors, implementation and published outputs. If these are treated as equivalent sources, implementation convenience can silently alter mathematical meaning.

## Decision

Mathematical definitions and statements remain canonical in the theory documents and claim registry. Computational code is a supporting realization. Reference vectors encode only declared cases. Generated books/sites and README pages are derived navigation/publication layers, not alternative mathematical authorities.

## Consequences

Changes to canonical mathematics must be reviewed as mathematics, with explicit domains, assumptions, proofs and claim status. Code migration cannot rewrite a theorem as a side effect. A publication workflow must preserve source IDs and provenance.

## Verification

Run relevant mathematical validation workflows and independently review the exact changed claim/proof scope. Engineering CI alone cannot accept a mathematical result.

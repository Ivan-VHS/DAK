# ADR-0003: Reaper/Pytyliki-only tool migration

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** Kaskad-owned validators, generators, tests and runtime helpers

## Context

The current Python and JavaScript/MJS package/scripts are legacy/bootstrap material. New toolchain code must not deepen dependence on those runtimes.

## Decision

New executable Kaskad-owned support logic belongs in Reaper or Pytyliki under the established project contracts. Existing Python/MJS tools remain until a replacement demonstrates equivalent validated output and preserves stable IDs, links, dependencies, error handling and provenance. No extension or removal is authorized solely by this ADR.

## Consequences

Migration is staged. Kaskad stays a math-first research corpus and does not become a second programming language or general application. Computational workflows consume explicit scientific inputs and cannot promote claims.

## Verification

Compare old and new outputs on canonical vectors and negative/boundary fixtures, validate schemas and all consumers, then run the corresponding Kaskad and companion-repository checks on pinned revisions.

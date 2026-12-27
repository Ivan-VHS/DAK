# ADR-0002: Application and launcher boundary

- **Status:** Accepted with follow-up
- **Date:** 2026-12-02
- **Scope:** root app entry points and desktop composition

## Context

The repository currently contains both `oplage_app.py` and `oplague_app.py`, alongside the `oplague/` package and multiple tools. Their import, packaging and command relationships must be understood before one is declared canonical.

## Decision

Do not delete or alias either root launcher until the actual entry-point call graph, CI invocations, packaging metadata, documentation and user workflows are traced. Separate the presentation shell from domain inspection and reporting so tests can import core use cases without initializing the GUI.

## Consequences

A later consolidation requires an explicit compatibility plan and tests for every supported invocation. This ADR does not claim that the two launchers are equivalent.

## Verification

Trace imports and executable entry points, then validate the selected launcher in CI on supported operating systems.

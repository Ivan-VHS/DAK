# NEXT-10 — Unified Flow Portal materialization

**Date:** 2026-12-04  
**Scope:** Make the DAK-owned Portal declared in the canonical graph exist as a publishable, source-linked static component. This task does not implement a live telemetry backend or alter cross-repository migration policy.

## Known / Inferred / Unknown

- **Known:** `federation/unified-flow.v1.json` declares Portal at `portal/`; `.github/workflows/portal-pages.yml` uploads `portal`; the directory was absent from the inspected `main` tree.
- **Known:** The graph and migration-package validator have a focused test module at `tests/test_migration_flow.py`.
- **Inferred:** A static, dependency-free site is the smallest implementation consistent with the Pages workflow and DAK's role as evidence coordinator.
- **Unknown:** GitHub Pages environment configuration and deployment permissions are not verified by this source change. Live CI state from peer repositories is not collected into this first static surface.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Re-read DAK architecture, ownership, migration rules and Pages workflow | None | Source files inspected | Preserve DAK ownership and existing Pages path | High | Verified |
| 2 | Confirm the declared Portal path is absent and identify its authoritative data sources | Stage 1 | Root tree + graph + workflow agree | Do not invent a separate Portal repository | High | Verified |
| 3 | Define the first Portal boundary as a static source-linked directory | Stage 2 | README records graph/schema/validator as authorities | Live metrics explicitly out of scope | High | Verified |
| 4 | Add accessible responsive HTML information architecture for all six repositories | Stage 3 | Each canonical repository has source, profile and CI links | Keep ownership labels aligned to graph | High | In progress |
| 5 | Add responsive styling with keyboard focus and reduced-motion behavior | Stage 4 | CSS has mobile, focus-visible and reduced-motion rules | No remote scripts, fonts or runtime assets | High | In progress |
| 6 | Document status semantics and publishing ownership | Stage 3 | Portal README states static/live evidence distinction | Never imply the page is a live CI dashboard | High | In progress |
| 7 | Add regression tests for component existence and canonical repository links | Stages 4–6 | `tests/test_migration_flow.py` checks the rendered surface | Keep tests within existing Python test convention | High | In progress |
| 8 | Validate graph, package examples and Portal contract | Stage 7 | Existing validator and focused tests pass | Report checks that were actually run | Medium | Predicted |
| 9 | Review full diff and open a draft PR | Stage 8 | Draft PR targets main; no direct main write | CI / branch rules may reveal further work | High | Predicted |
| 10 | Reconcile CI and record next work for live evidence aggregation | Stage 9 | PR checks observed; remaining work classified | Pages deploy requires its own environment approval/configuration | Medium | Predicted |

## Non-goals

- No new Portal repository.
- No second authoritative copy of the migration graph.
- No claim of distributed atomic merge.
- No live CI metrics, dynamic backend, client-side script or cross-repository credential in the static page.
- No deployment, publication or merge as part of this task.

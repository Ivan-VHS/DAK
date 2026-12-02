# Ivan-VHS Ecosystem Release Governance

**Implementation:** v1 · **Host tooling:** `Ivan-VHS/DAK` · **Policy:** fail closed

This subsystem discovers the repositories visible to the authenticated GitHub API identity, records exact default-branch commit/tree revisions, reads versioned project contracts and CI check-runs, derives declared dependency edges, generates a compatibility matrix, validates migration evidence, and writes a release manifest only when every mandatory gate is satisfied.

## Commands

```bash
python tools/ivhs_release_orchestrator.py validate-migrations
python tools/ivhs_release_orchestrator.py audit --release-version IVHS-2026.12.0
python tools/ivhs_release_orchestrator.py release --release-version IVHS-2026.12.0
```

Set `GITHUB_TOKEN` or `GH_TOKEN` to a token that can read every repository that must be inventoried. Output is written to `build/ivhs-release/`:

- `repository-catalog.v1.json`
- `dependency-graph.v1.json`
- `compatibility-matrix.v1.json` and `.md`
- `release-audit.v1.json`
- `IVHS-YYYY.MM.PATCH.manifest.json`, only when the audit has zero blockers and the immutable target does not already exist.

## Evidence rules

Catalog entries use a commit SHA and complete Git tree from the same default-branch snapshot. A project version is accepted from its contract, a policy-declared version source, or a Git tag only when that tag points at the exact selected commit. Pre-release component versions are rejected by default.

Dependency edges come from declared `provides`/`consumes` interfaces or explicit integration records. Shared peer contracts remain undirected governance relationships rather than invented runtime dependencies. Kaskad is included in the catalog with its specification version, but its declared mathematical-only boundary excludes it from the runtime graph.

DAK's existing federation graph is reconciled against current peer commits. Old submodule pins produce `stale-source-pin`. The matrix's `declared-contract` state means an interface is declared; it does not claim that a cross-repository runtime test has passed.

## Migration registry

`federation/ivhs-migration-registry.v1.json` is intentionally initialized with an empty migration list and `review.status=pending`. This is a blocker, not proof that there are no migrations. A completed review is fingerprinted against the current catalog snapshot and migration list. Any source or registry change invalidates the review.

Each verified migration requires a canonical owner, current full commit SHA, existing evidence paths, tests, successful check-run IDs for that same SHA, CI run URL, and confirmation that all consumers have migrated.

## Release safety boundary

The orchestrator does not build or execute peer code, modify submodule pins, create Git tags, publish GitHub Releases, or infer ownership of arbitrary features. It writes audit artifacts; an immutable stable manifest is generated only when all required repository, version, contract, CI, integration-pin, and migration-review gates pass.

The catalog scope is limited to repositories visible to the configured GitHub API identity. Grant read access to all private repositories that must be included. Newly discovered repositories require explicit policy classification or exclusion.

# Research automation

Scripts maintain repository structure, validate machine-readable research
records, generate derived indexes, and prepare explicitly configured
cross-repository updates. They are supporting tools, not theorem provers.

## Naming and compatibility

New JavaScript and shell entry points use lowercase `kebab-case`. Python
modules retain `snake_case`, which is the normal importable Python convention.
The old underscore-named JavaScript and shell paths remain thin compatibility
wrappers; first-party workflows use the canonical paths below.

## Read-only validators

| Entry point | Contract checked | Boundary |
|---|---|---|
| `validate-foundation.mjs` | Project/quality contracts, notation, documentation requirements, language markers, and base reference-vector arithmetic | Checks the registered requirements; does not establish mathematical truth |
| `validate-k3-contract.mjs` | K3 claim records, dependency integrity, reference data, catalogue integrity, and selected local links | Does not verify proof derivations |
| `validate-framework-mathematics.mjs` | KFW source vocabulary, term inventory, typed records, and consistency constraints | KFW remains an independent proposed model |
| `validate-gauss-sea.mjs` | Gauss Sea registry/schema, status vocabulary, source paths, dependency references, and acyclicity | Preserves the explicit boundary from K3 axiomatics |
| `validate-integer-multiplicity-evidence.mjs` | Integer-multiplicity evidence records, exact arithmetic checks, required references, and registry consistency | Validates evidence structure and finite calculations only |
| `validate-kaskad-konyaev-crosswalk.mjs` | Research-family IDs, bridge IDs/statuses, references, and Kaskad source inventory | Checks recorded crosswalk integrity, not the validity of every proposed bridge |
| `validate-leibniz-kaskad-crosswalk.mjs` | Leibniz-family records, the 20 typed bridges, references, and generated-output inventory | Does not prove historical or mathematical priority |
| `validate-omega-framework.mjs` | K3-Omega claim IDs, statuses, scopes, proof references, source files, and dependencies | Does not upgrade open claims |
| `validate-scientific-review-gate.mjs` | The 60-point review register, unique IDs, evidence paths, Markdown traceability, and readiness consistency | A repository gate is not independent academic review |
| `validate-structural-claims.mjs` | Structural claim registry, schemas, IDs, statuses, sources, theorem passports, and dependency links | Does not prove the registered structural claims |
| `validate-book-edition.mjs --check` | Edition identity, author/rights metadata, source map, inclusion modes, and source availability | Read-only preflight |
| `verify-repository-structure.sh` | Required directories/files and navigation entries in `docs/INDEX.md` | Checks repository shape, not mathematical correctness |

Run validators from the repository root unless a workflow states otherwise.
A successful exit certifies only the conditions implemented by that validator
on the exact revision tested.

## Derived dependency graphs

Generate the K3 claim graph after changing its canonical registry:

```sh
node scripts/generate-k3-claim-dependency-graph.mjs --write
node scripts/generate-k3-claim-dependency-graph.mjs --check
```

Generate or check the structural claim graph:

```sh
node scripts/generate-structural-claim-dependency-graph.mjs --write
node scripts/generate-structural-claim-dependency-graph.mjs --check
```

`--check` verifies that a committed derived graph matches its canonical
registry. `--write` updates the derived JSON file. Both generators reject
invalid or cyclic dependency references; neither evaluates proof correctness
or changes claim statuses.

## Editorial build

```sh
node scripts/validate-book-edition.mjs --check
node scripts/validate-book-edition.mjs --build
```

The build command writes the review manuscript and provenance manifest under
`book/build/`. Treat those files as generated review artifacts, not as a
replacement for canonical source documents.

## Cross-repository documentation sync

`sync-vyunenko-docs.mjs` is intended to run through
`.github/workflows/vyunenko-ecosystem-sync.yml`. It requires
`IVAN_VHS_SYNC_TOKEN` with the documented repository write permissions and
opens documentation-sync pull requests in dependent repositories. Do not run
it as a local read-only validator: it performs external writes when a valid
credential is present.

The legacy entry points `sync_vyunenko_docs.mjs`,
`validate_book_edition.mjs`, and `verify_repository_structure.sh` forward
to their kebab-case replacements and should not be used by new workflows.

## Legacy Python graph checker

`validate_k3_claim_graph.py` is retained as compatibility/bootstrap code and
is imported by `tests/test_k3_claim_graph.py`. Its filename follows Python's
`snake_case` module convention. New executable support logic follows the
Reaper/Pytyliki implementation policy in `AGENTS.md`; do not add new Python
or JavaScript validators or tests as a migration shortcut.

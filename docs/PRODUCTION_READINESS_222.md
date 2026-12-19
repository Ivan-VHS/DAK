# Duck OS and application production-readiness gate (222)

This package turns the supplied 222-point checklist into a profile-aware evidence ledger.
The original 13 sections, 222 item numbers, scope labels and Russian descriptions are preserved in
[`native/production_readiness/data/catalog.tsv`](../native/production_readiness/data/catalog.tsv).

## Two independent profiles

- `os` selects `[ОС]` and `[ОБА]` items.
- `app` selects `[APP]` and `[ОБА]` items.
- A shared `[ОБА]` item has separate OS and app evidence records. Passing one profile does not
  silently pass the other.

## Evidence states

`unknown` is implicit when no row exists. The ledger accepts `planned`, `partial`, `verified` and
`blocked`. A `verified` row must provide all four provenance fields: exact command, artifact/report,
target profile and source revision. Evidence rows use one record per item/profile pair.

`candidate_for_review` is emitted only when every item applicable to the selected profile has a
`verified` record. It means *candidate for human review*, not automatic approval, certification or
proof that the recorded command was executed. The tool validates catalog shape, evidence structure,
profile scope and completeness; it does not execute OS, app, security, hardware, load, recovery or
legal checks and cannot authenticate an externally supplied artifact.

## Build

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target dak-readiness dak-production-readiness-tests --parallel
ctest --test-dir build -R dak-production-readiness --output-on-failure
```

Or build the standalone host tool:

```sh
cmake -S native/production_readiness -B build/production-readiness -DBUILD_TESTING=ON
cmake --build build/production-readiness --parallel
ctest --test-dir build/production-readiness --output-on-failure
```

## Use

Validate the immutable catalog:

```sh
build/native/production_readiness/dak-readiness validate native/production_readiness/data/catalog.tsv
```

Create a working ledger by copying `evidence.template.tsv`, then add one row per evaluated item/profile:

```text
item_id  profile  status  command  artifact  target  revision
1        os       verified  ctest --output-on-failure  artifacts/os-tests.txt  x86_64-qemu  <commit-sha>
```

Fields are tab-separated. Do not use `verified` until the referenced check has actually passed on the named target and the report is retained. The command and artifact are provenance references, not automatically re-run by the ledger.

Generate a human-readable summary or machine-readable JSON:

```sh
build/native/production_readiness/dak-readiness report os native/production_readiness/data/catalog.tsv path/to/evidence.tsv
build/native/production_readiness/dak-readiness report app native/production_readiness/data/catalog.tsv path/to/evidence.tsv --json
```

Exit codes: `0` — all selected items are recorded verified and the result is ready for human review;
`2` — invalid command, catalog or evidence; `3` — the profile has unknown, planned, partial or blocked items.

## Reaper policy

`policy/specs/system/production_readiness_222.rpr` owns the human-facing policy decision:
profile selection, scope inclusion, evidence completeness, summary reconciliation and the mandatory
human go/no-go signoff. Its regression cases are in
`policy/tests/production_readiness_222_tests.rpr`.

## Safety and interpretation

- The C11 executable is a host-side, read-only checker. It does not touch devices, services, mounts,
  firmware, kernel state or application data.
- The C11 parser is bounded, rejects malformed and duplicate records, and validates the complete
  ordered 222-item catalog before reporting.
- A report is only as trustworthy as the supplied evidence references. Keep CI logs, target details,
  checksums and review records in the artifact store.
- `candidate_for_review` does not override required approvals, security review, branch protection,
  legal review, actual target qualification or the release owner.

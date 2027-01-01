# OPlague Evidence Case v1

**Status:** local Python CLI and library implemented; desktop workbench integration is not yet connected.

## Purpose

An evidence case groups already-collected device, package, signature or telemetry records into one reviewable incident/maintenance history. Each entry records a source label, kind, capture time and JSON payload with a payload digest and previous-entry digest.

## Contract

- Schema: `oplague.evidence-case.v1`.
- Local JSON only; no external service, automatic device query, driver operation or package execution.
- Up to 4096 entries, 1 MiB per canonical payload and 16 MiB per case file.
- Case IDs, evidence kinds and source labels are bounded ASCII tokens.
- Timestamps and sequence numbers are monotonic; gaps and time regression are rejected.
- Payload and chain digests use SHA-256 over canonical JSON.
- Output creation refuses to overwrite an existing file by default. `--overwrite` is an explicit append-output replacement choice.
- Unknown fields/values are not silently turned into safety conclusions.

## CLI

Create a case:

```sh
python tools/evidence_case.py create --case-id repair-001 --output repair-001.json
```

Append a JSON evidence payload (the payload must be a JSON object):

```sh
python tools/evidence_case.py append --input repair-001.json --output repair-001.next.json --kind device.snapshot --source pnp.inventory --payload snapshot.json
```

Verify the complete chain:

```sh
python tools/evidence_case.py verify --input repair-001.next.json
```

The CLI prints a compact verification report including entry count and chain head.

## Trust boundary

A hash chain detects changes relative to the current file but is not a digital signature, trusted timestamp, publisher identity proof or immutable storage. A party able to rewrite the entire file can recompute the chain. Do not describe a valid case as signed, certified, authentic or safe. Authenticode and publisher trust remain separate evidence sources. The case file is a review aid, not permission to install, load or execute a driver.

## Verification

`python -m unittest tests.test_evidence_case -v` checks append and verification, payload tampering, chain order, duplicate JSON keys, schema rejection, bounded tokens and no-overwrite behavior.

# Seamvault v1.0.0 — sealed commitment contracts

Seamvault is a local-first application for commitments, decisions and obligations represented as sealed contracts with explicit invariants and evidence-backed results. It is not a conventional task list.

## Product state model

- `draft`: a pact can still be edited before it is registered and sealed.
- `sealed`: the pact terms are fixed; only a valid adjudication can admit fulfillment.
- `fulfilled`: a `PactResult` containing the pact ID, logical tick, weight and non-empty evidence has been appended once to the ledger.
- `void`: the current logical tick is later than the pact deadline.

Pact record:

`[schema, id, title, weight, deadline_tick, sealed, origin_seed, dependencies]`

Ledger record:

`[schema, seed, tick, pacts, results, history]`

A new dependency must reference an earlier sealed pact. The insertion rule provides a deterministic DAG and rejects forward edges and cycles by construction. The ledger preserves insertion order; it does not sort away causal history.

## Source layout

- `core/pact_core.rpr`: pact schema, validation, sealing, adjudication and fulfillment.
- `core/vault_ledger.rpr`: bounded deterministic ledger, causal dependency checks, result journal and report.
- `shell/desktop_shell.rpr`: wide/medium desktop presentation policy.
- `shell/mobile_shell.rpr`: compact/expanded mobile presentation policy.
- `app/seamvault.rpr`: executable reference conformance fixture.
- `tests/conformance.rpr`: positive and negative domain contracts.
- `application.contract.json`: DAK application registration and capability boundaries.

Mora uses `ecosystem/mora/seamvault.js` as the user-space implementation adapter and exposes the product as a responsive local panel.

## Build and verification

From the DAK repository root, with the Reaper reference runtime available on `PYTHONPATH`:

```sh
python apps/seamvault/build.py
python apps/seamvault/release.py
node --test ecosystem/mora/tests/seamvault.test.mjs
python -m unittest discover -s tests -p 'test_seamvault_contract.py' -v
```

The build script checks every Seamvault Reaper module, runs its conformance fixture and application entry using the reference engine and VM, and records source digests in `dist/`. The release script stamps the checked source package as `SV-100-OMEGA`. These are source/reference-runtime release artifacts, not a native executable or a personal-data capsule.

## .svl capsules

The Mora prototype lets the user export and import a manually selected `.svl` JSON capsule. The payload is canonicalized before a SHA-256 digest is generated and verified. This detects content changes relative to the embedded digest but does not authenticate the author, establish publisher trust, or provide a digital signature.

Capsule exchange is a manual file workflow. There is no cloud sync, peer sync, automatic reconciliation, native storage service, scheduler, or background reminder service in this version.

## Maturity boundary

The Reaper domain source and reference conformance package are versioned. The Mora user-space panel is a local browser implementation backed by the current browser profile, not a native desktop/mobile binary. Native C17 parity, native provider registration, crash-safe durable journaling, signed/authenticated capsule provenance and cross-device synchronization remain future gates. The application stays marked `partial` until those gates are implemented and verified.

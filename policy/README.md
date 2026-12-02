# DAK Policy and Contract Registry

This directory is the stable entry point for DAK policy ownership, maturity and verification status.

## Authoritative source locations

Reaper policy sources remain in their current domain locations until a dedicated path-migration change can update and verify every import, caller, CI path filter and release reference together:

- `duckos/**/*.rpr` — system, kernel, security, device and service policy specifications.
- `applications/*.rpr` — application-domain and workflow contracts.
- `contract_tests.rpr`, `core_mvp_tests.rpr`, `system_platform_tests.rpr` — root-level integration and conformance suites.
- `schemas/*.schema.json` — versioned JSON interface contracts.
- `duckos/system/software_taxonomy.rpr` — five-layer catalogue of 32 software types; its machine-readable source is `.architecture/software-taxonomy.v1.json`.

Do not duplicate a source contract into this directory. The registry links the authoritative file and its evidence.

## Status vocabulary

- `planned`: specification exists or capability is proposed; no qualifying contract test is recorded.
- `contract-tested`: the declared Reaper or host contract has an automated passing test; this does not prove kernel enforcement.
- `kernel-enforced`: the native kernel path implements the rule and a relevant native/boot test exercises that path.

A status is only as broad as its listed test. In particular, a QEMU marker proving IDT installation does not prove all exception handlers have been fault-injected.

See [POLICY_STATUS.md](POLICY_STATUS.md) for the current evidence ledger.

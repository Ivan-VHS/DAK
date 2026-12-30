# Duck system-program catalogue v1 — 563 entries

**Owner:** Duck / `Ivan-VHS/DAK`  
**Control language:** Reaper (`.rpr`)  
**Catalogue:** `system-programs/system-program-catalog.v1.json`  
**Reaper source:** `system-programs/system-program-catalog.rpr`

## Scope

The package defines 563 unique system-program identities and Reaper policy entry points across 21 OS domains. Each entry has a stable identifier, category, summary, required effect, capability, native adapter and allowed reference-runtime profiles.

Every entry has a named `duck_sys_NNN` function. The functions share one validator and one admission contract so the policy and error handling remain consistent.

## Maturity and execution

All entries are marked `specified`. This is not a claim that 563 separate native binaries, kernel services or drivers already exist. The Reaper code validates and plans requests; it does not itself invoke privileged actions.

Admission fails closed for unknown IDs, malformed requests, denied profiles, missing capabilities, missing native providers and providers that are not yet integrated. The C11 admission boundary mirrors this policy and performs no syscall or hardware operation. Existing DABI64 and the system runtime remain the native integration contracts.

A program may be promoted to `integrated` only after its DAK-owned native provider is implemented, the capability and adapter are registered, the versioned ABI has regression coverage, and the target/boot/session path has execution evidence.

## Verification

- `python tools/validate_duck_system_program_catalog.py`
- `python -m reaper --check system-programs/system-program-catalog.rpr`
- `python -m reaper system-programs/system-program-catalog-smoke.rpr`
- C11 regression test: `dak-system-program-catalog`

The Reaper smoke test runs on the host reference runtime only. It does not access devices, firmware, mounts or kernel state.

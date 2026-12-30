# Repository change-plan implementation — wave 1

**Date:** 2026-12-28  
**Branch:** `maintenance/plan-wave-1-20261228`  
**Scope:** Baseline and integration guardrails for Duck.

## Ownership boundaries

- DAK owns the Duck platform: boot, kernel, system services, native ABI integration, Mora desktop and application/runtime policy.
- Reaper owns the language/compiler and DABI64 language-facing target contract.
- Pytyliki supplies read-only host-characterization evidence; OPlague supplies bounded Windows device/driver evidence.
- Imported source trees remain source trees. Their presence does not prove a native Duck port or kernel integration.
- Builder-UPT remains an external build orchestrator until its source, license, inventory and sync behavior are separately qualified.

## Wave 1 acceptance

- [ ] Inventory supported boot targets and distinguish hardware-tested, emulator-tested, host-only and planned paths.
- [ ] Audit memory/VFS/IPC boundaries for invalid lengths, integer overflow, lifecycle and failure propagation.
- [ ] Keep source federation pinned to exact upstream commits and verify inventory/provenance before sync.
- [ ] Keep Mora and user-space applications outside privileged kernel authority unless a documented service boundary grants it.
- [ ] Bind every release artifact to target, source commit, build profile, test evidence and checksum.

## Existing verification entry points

```sh
python tools/federate_repositories.py validate --json
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
```

Run target-specific kernel/boot checks only for the hardware or emulator profiles actually supported by the repository. Do not infer boot readiness from the existence of a build workflow.

## Explicit non-goals

This wave does not port every federated application into Duck, add privileged driver operations, or change the Mora visual identity. Builder-UPT is not added to the source portfolio by assumption.

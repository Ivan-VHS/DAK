# Duck OS system programs — v1

This package defines **563 stable system-program command IDs** and Reaper request constructors for Duck.

## Contents

- catalog.v1.json: canonical inventory, command metadata and maturity state.
- all.rpr: 563 exported Reaper functions, one for each command.
- native/reaper/src/system_programs.c: native lookup, plan validation and SystemHost dispatch gate.
- native/reaper/tests/test_system_programs.c: catalogue and authorization regression tests.

## Execution boundary

39 entries have exact routes to operations already present in DAK SystemHost v1. 524 entries are explicitly marked adapter-required. A direct route still needs a trusted host dispatch callback that implements and validates its operation-specific payload.

Each Reaper function constructs a versioned descriptor. It does not directly issue syscalls, map hardware, launch processes or bypass capability checks. The native bridge verifies the stable ID/command pair, caps buffers at the existing one-MiB ABI limit, requires explicit confirmation for mutating/privileged commands and delegates capability enforcement to dak_system_invoke.

This change does **not** claim that all 563 commands already have native implementations or that Reaper VM-to-SystemHost invocation binding is complete. Adapter-required entries fail closed until a service/device/native backend is integrated.

Default mode is inspect-only. No command receives ambient authority or silently succeeds when its backend is absent.

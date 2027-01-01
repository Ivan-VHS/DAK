# Duck OneCore — unified system application

**Application ID:** `dak.onecore`  
**Display name:** `Duck OneCore`  
**Subsystem scope:** 55 stable kernel IDs  
**Core architecture:** Platform Core → Execution & Trust Core → Device & I/O Fabric.

Duck OneCore is the single system-application surface over the existing native subsystem lifecycle. It deliberately reuses `kernel/subsystems/registry.h`, `kernel/subsystems/registry.c`, `kernel/subsystems/system.h` and `kernel/subsystems/system.c`; it does not create a second runtime registry or a process per subsystem.

## Unified system composition

The native product gate is:

`P = Π(i=1..55) ready_i`

where `ready_i = 1` only while subsystem `i` is in `READY`; `DECLARED`, `STARTING`, `DEGRADED` and `FAILED` contribute `0`.

| Product result | OneCore state | Meaning |
|---|---|---|
| `P = 1` | `READY` | All 55 subsystems are ready. |
| `P = 0`, no failures | `DEGRADED` | At least one subsystem is not ready; no subsystem has failed. |
| `P = 0`, one or more failures | `BLOCKED` | A subsystem failure prevents the application from claiming system readiness. |

The product gate is intentionally strict. It does not turn planned or contract-only subsystems into successful runtime capabilities.

## Unified startup

The native orchestrator preserves the existing three-core gate. Platform Core owns subsystem IDs 1–15. Execution & Trust Core owns 16–30 and may start only after Platform Core is fully ready. Device & I/O Fabric owns 31–55 and may start only after Execution & Trust Core is fully ready. The canonical list, individual dependencies, maturity, runtime-integration evidence and hardware-qualification status remain in `.architecture/kernel-subsystems.v1.json`.

## Integration points

- `DAK/system/onecore.rpr` is the single Reaper application entrypoint and policy-composition surface; the former parallel `core55_registry.rpr` table is retired.
- `.architecture/kernel-subsystems.v1.json` is the sole per-subsystem ownership, dependency and maturity map.
- `kernel/subsystems/system.c` exposes `dak_kernel_system_product_snapshot_get`, the native multiplicative readiness evaluator.
- `kernel/subsystems/registry.c` remains the sole owner of the 55 runtime subsystem states.
- `DAK/system/onecore.v1.json` records the application identity and ABI contract.
- `tests/test_kernel_system_cores.c` verifies all-ready, degraded and blocked product states.
- `DAK/system/onecore_tests.rpr` verifies OneCore policy composition, stable ID selection and canonical ownership paths.

## Important maturity distinction

`partial-source`, `contract-only` and `planned` remain exactly as represented in the canonical subsystem manifest. A runtime state can become `READY` only after the real subsystem initializer reports success; merely importing a Reaper contract or finding a source file is not enough. Passing host tests verifies the state machine and the product gate, not physical-hardware qualification or a bootable production image.

## Focused verification

```sh
cmake -S . -B build/onecore -DBUILD_TESTING=ON
cmake --build build/onecore --target dak_kernel_three_core_tests
ctest --test-dir build/onecore -R dak-kernel-three-core-orchestration --output-on-failure

PYTHONPATH=projects/reaper python -m reaper --check DAK/system/onecore.rpr
PYTHONPATH=projects/reaper python -m reaper DAK/system/onecore_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm DAK/system/onecore_tests.rpr
PYTHONPATH=projects/reaper python -m reaper tests/reaper/onecore_integration_tests.rpr
```

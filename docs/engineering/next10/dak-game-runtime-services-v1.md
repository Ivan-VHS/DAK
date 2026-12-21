# NEXT-10: DAK Game Runtime Services v1

**Status:** host-side C17 service kernels submitted; CI pending.

| Stage | Outcome | Acceptance gate | Status |
|---|---|---|---|
| 1 | Render graph dependency compiler | Deterministic DAG ordering, cycle and capacity tests | Implemented |
| 2 | Generation-safe asset metadata registry | Stale handle, reference, async token and capacity tests | Implemented |
| 3 | Atomic hot-reload metadata swap | Failed stage preserves ready version; commit promotes staged version | Implemented |
| 4 | Replay event journal | Sequence/tick/checksum validation; callback only after full pre-validation | Implemented |
| 5 | CMake/CTest/sanitizer integration | CI build and dedicated service test pass | Pending |
| 6 | External asset provider adapter | cancellation, byte verification and lifetime tests | Predicted |
| 7 | Render resource/barrier model | graph resource lifetime and aliasing tests | Predicted |
| 8 | Durable replay checkpoint adapter | WAL/fixity/recovery failure-injection tests | Predicted |
| 9 | Scene hierarchy and transform propagation | cycle-safe reparenting and generation tests | Predicted |
| 10 | Full game-runtime integration | cross-repo deterministic fixture and target evidence | Predicted |

## Known / Inferred / Unknown

- **Known:** render graph, asset lifecycle metadata and replay journal logic are C17 host modules with bounded caller-owned storage.
- **Known:** the Vulkan/device backend, file transport, durable replay store and callback rollback are not implemented here.
- **Inferred:** a provider interface can connect the lifecycle kernels without giving those kernels direct device authority.
- **Unknown:** runtime timings and target hardware behavior until CI and declared hardware qualification complete.

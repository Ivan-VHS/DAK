# DAK ANTHEM Mobile Runtime — implementation status

**Target:** DAK-owned native C11 runtime + Reaper policy contracts  
**Integration branch:** `feat/dak-p0-foundation-c-reaper-20261207`  
**Review:** existing Draft PR #419; `main` remains untouched.

## Delivered in this branch

- `native/anthem/include/dak/anthem_runtime.h` — stable status codes and bounded PMM, arena, fixed event queue, rectangle, capability and frame-budget interfaces.
- `native/anthem/src/anthem_runtime.c` — host-testable C11 implementation with checked accounting, allocation bounds, fixed-capacity queue admission, overflow-safe rectangle geometry and fail-closed capability/frame-mode checks.
- `native/anthem/tests/test_anthem_runtime.c` — negative and boundary tests for page accounting, failed-allocation atomicity, queue saturation, capability masks and unsupported refresh rates.
- `policy/specs/mobile/anthem_runtime_contracts.rpr` — Reaper policy contracts for bounded alignment, PMM admission, frame budgets, ingress validation and durable CoW publication.
- `policy/tests/anthem_runtime_contracts_tests.rpr` — Reaper parity vectors.
- Root CMake now builds the native library and registers its host test with CTest.

## Architecture mapping

| Manifest subsystem | Current evidence | Maturity / remaining integration |
|---|---|---|
| Reaper stream and bounded execution | Reaper admission contracts and C status/bounds API | Policy/reference layer; runtime execution limits must be enforced by actual callers |
| PMM / arena | Checked accounting model and bounded arena allocator | Host primitive; not the boot-time physical allocator or MMU |
| RT scheduler | Existing system roadmap and scheduler policy design | Not yet wired to timer IRQ/context switch; no hard real-time claim |
| IPC / event bus | Fixed-size C ring queue | Host library; ownership, capability lookup, blocking/wakeup and kernel callsites pending |
| ANTHEM-FS / CoW | Reaper durability/publication contract | No block driver, journal, filesystem tree or power-loss recovery implemented by this patch |
| DAK-UI / compositor | Rectangle intersection and frame budget helper | No display/touch driver, GPU fence or 60/120 Hz hardware qualification |
| Radio / sensor / power | Ingress and capability policy contract | No modem, Wi-Fi, BLE, sensor or thermal device driver |
| Sandbox / capabilities | Fail-closed bit helper and policy parity | Not a replacement for the existing native capability ledger or privileged syscall checks |
| МОСТ | Existing localized naming/policy concept retained | No independent parser, localization ABI or compiler feature is claimed |

## Safety and qualification notes

This delivery is a **host-testable foundation**, not a bootable mobile OS image. The C module is deliberately not linked into the Stage 1 freestanding boot path: its allocator accepts caller-supplied host addresses and must not be mistaken for a physical allocator. A later integration must bind each API to the kernel's real ownership, locking, interrupt and device contracts before privileged use.

The specification's checksum example is a metadata checksum demonstration, not cryptographic integrity. Production ANTHEM-FS must use a documented integrity algorithm, durable ordering, journaling/recovery and device flush semantics. CoW publication must follow successful persistence, not merely successful in-memory validation.

## Verification

The C tests are registered in CTest under `dak_anthem_runtime_tests`. Reaper vectors are registered as source-level policy tests and must be run by the repository's Reaper test harness. CI and target-hardware qualification are reported separately; this document does not assert either has passed.

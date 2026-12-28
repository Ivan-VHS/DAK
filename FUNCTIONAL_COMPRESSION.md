# Functional Compression Contract — DAK

**Target:** DAK operating system and platform runtime  
**Status:** Target architecture added; implementation refactor remains gated on caller/dependency audit and parity tests.

Свести системные запросы к четырём стадиям без объединения ядра, драйверов, DABI64, desktop и host tooling в один монолит.

## Four public orchestration mechanisms

| Mechanism | Responsibility | Existing operation families absorbed |
|---|---|---|
| `resolve` | Канонизировать boot/platform descriptors, target, DABI64 contracts, capabilities, process/service requests и validated handles. | boot-info validation, ABI decoding, target/capability lookup, syscall input validation, service request normalization |
| `plan` | Построить resource/execution plan для memory mapping, scheduling, IPC, driver/service routing и desktop session. | memory-region planning, scheduling/admission, process/IPC plans, device/service graph, budget and fallback selection |
| `execute` | Выполнить kernel, memory, scheduler, syscall, driver и service handlers через явные ABI/backend boundaries. | VM and physical memory operations, process/thread lifecycle, scheduler, syscall dispatch, driver ABI, compositor/service execution |
| `commit` | Зафиксировать допустимые state transitions, IPC replies, event/telemetry records и persistent outputs через соответствующий authority. | state transition commit, handle/resource release, event emission, telemetry, install/session receipts |

## Implementation owners

- `DAK/kernel/`
- `DAK/drivers/`
- `DAK/platform/`
- `DAK/module_abi.py`
- `contracts/`
- `DAK/nexus/`
- `DAK/gpu/`
- `.architecture/`
- `DAK/graphics/`
- `DAK/compat/`
- `DAK/desktop/`
- `DAK/services/`
- `DAK/cli.py`
- `tests/`

## Non-negotiable guards

- Kernel implementation не зависит от hosted UI/runtime; desktop не знает kernel internals.
- DABI64, driver ABI, syscall ABI и serialized formats versioned и backwards-compatible.
- Privileged mutation идёт только через отдельную capability authority; planning сам по себе ничего не меняет.
- CPU/GPU/architecture-specific handlers остаются отдельными backend implementations.

## Migration order

1. Inventory exported functions and real call sites; separate wrappers, data/config and leaf algorithms.
2. Move repeated formats, presets, thresholds, units and profiles into typed registries.
3. Route public operations through the four mechanisms while keeping specialized handlers behind them.
4. Add old/new parity tests for normal, boundary, failure, determinism and compatibility cases.
5. Delete a duplicate public implementation only after proving it has no remaining callers and CI passes.

**Important:** This contract does not claim that the source-code migration is already complete. It defines the safe target and the exact migration gate; existing implementation files are intentionally untouched in this first commit.

# Pytyliki — application consolidation standard v1

**Status:** repository-specific integration contract and implementation gate. This document records the current application shape and defines how existing working parts become one coherent product without inventing backend parity.

## Product boundary

Pytyliki is the native systems workbench for processor discovery, bounded CPU/memory/numerical measurement and machine-evidence reporting.

Consolidation means one user journey, shared contracts and clear module ownership. It does not mean merging unrelated repositories, rewriting working subsystems, or creating a generic `utils` layer.

## Unified application model

- **Native core:** C11 owns processor profile, memory primitives and bounded benchmark suites.
- **Workbench service:** `pytyliki-workbench-cli` is the supported native backend for profile and suite operations.
- **Desktop shell:** `desktop/pytyliki_desktop.py` presents the supported operations; it must remain a thin client of the native CLI.
- **Report layer:** Every run emits the versioned `pytyliki.report.v1` envelope with host/build/workload identity, configuration, checksums and results.
- **Optional adapters:** Platform-specific collectors are isolated behind explicit adapters and must not broaden the default read-only contract.

## Canonical user workflows

1. Open Workbench or invoke `pytyliki-workbench-cli`.
2. Collect the read-only processor profile (`--profile --json`).
3. Run the bounded measurement suite (`--suite --repeat 1..10 --json`).
4. Review checksums, warm-up/repeat settings, host metadata and limits in the same report view.
5. Export or compare reports only when machine/build/workload identity and measurement parameters are compatible.

## Shared contracts

- C11 core is authoritative for native measurements; the desktop does not reimplement calculations.
- One result envelope: `pytyliki.report.v1`; diagnostics and exit statuses are consistent across all commands.
- Processor discovery and tests remain read-only; no clock, voltage, firmware, device, affinity or scheduler mutation.
- All workloads are bounded by explicit repeat, memory, duration and output limits.
- Historical `src/cli.c` and excluded `src/win_gui.c` are not silently reintroduced into the supported Workbench path.

## Entry points

- `pytyliki-workbench-cli --profile --json`
- `pytyliki-workbench-cli --suite --repeat 3 --json`
- `desktop/pytyliki_desktop.py`
- CMake target `pytyliki-workbench-cli`

## State and lifecycle

Keep each measurement self-contained and reproducible. Persisted reports are immutable evidence records; calibration and comparison metadata must not be silently rewritten. No daemon or background monitor is implied by the current workbench.

## Error and diagnostic contract

Normalize native failures into stable error category, operation, host/API context, limit or unsupported capability. Never substitute zero or an empty successful result for a failed probe.

## Security and side-effect boundary

No hardware tuning or privileged write path. Embedded MMIO/DMA examples remain fake/test backends. Optional peer integration is local-source opt-in and is never downloaded automatically.

## Verification baseline

- `cmake -S . -B build -DBUILD_TESTING=OFF`
- `cmake --build build --config Release --target pytyliki-workbench-cli`
- `pytyliki-workbench-cli --profile --json`
- `pytyliki-workbench-cli --suite --repeat 3 --json`
- Run focused CTest and sanitizers for changed native modules.

## Explicit non-goals and unqualified capabilities

- Hardware tuning or overclocking.
- Physical MMIO/DMA execution in the Workbench.
- Universal performance ranking from a single host run.
- A second desktop implementation unrelated to the supported C11 backend.

## Implementation sequence

1. Enumerate all historical command-line operations and mark each supported, migrated, obsolete or test-only.
2. Route every supported action through one C11 workbench command contract and report schema.
3. Make the Tk desktop discover commands from a small versioned operation catalogue rather than duplicating flags or business logic.
4. Add end-to-end tests that compare UI requests with direct CLI requests byte-for-byte at the report boundary.
5. Remove obsolete entry points only after migration tests and release compatibility are complete.

## Acceptance gate

The application is consolidated only when every advertised operation has one owner, one versioned request/result contract, deterministic error behavior, an explicit state/side-effect policy, tests at the module and end-to-end workflow boundaries, and documentation generated from the actual supported entry points. A manifest or architecture document alone is not evidence that a runtime feature has been implemented.

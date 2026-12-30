# Integrated Workbench adoption

**Product entry point:** Pytyliki Workbench  
**Canonical native implementation:** C11 / CMake  
**UI:** desktop/pytyliki_desktop.py  
**Machine-readable application model:** [workbench-capabilities.v1.json](../catalogs/workbench-capabilities.v1.json)

## Application surfaces

The recovered host-system capabilities are no longer separate historical products or standalone commands. They are routed into the current application surfaces:

- **Process Observatory** — host process, descriptor, service and crash evidence.
- **File Integrity** — read-only file inspection, content comparison, archive and filesystem evidence.
- **Memory Insights** — bounded memory measurement, pressure evidence and concurrency benchmarks.
- **Runtime & Boot** — DAK/Mora owns kernel, boot and runtime state; Pytyliki supplies only host-side diagnostics.
- **IPC & Network Lab** — local IPC observation, event-loop benchmarks and non-mutating isolation previews.
- **Security Posture** — DAK and Reaper own policy and privileged capability boundaries.
- **Device & Storage Evidence** — OPlague owns device, driver, package and storage evidence.
- **System Events** — bounded read-only filesystem/system observation.

The 96 entries use new stable IDs and application names. There are 2 entries with existing/partial source evidence and 94 planned capabilities. Planned items remain disabled and are not described as shipped functionality.

## Existing source reused

- Host telemetry and trend analysis remain in `tools/pytyliki_watch.py` with its existing tests and report schema.
- File comparison is integrated into the native Workbench through `src/file_integrity.h`, `src/file_integrity.c` and `src/workbench_cli.c`.
- The desktop surface invokes the integrated Workbench CLI with separate arguments and without a shell.
- DAK owns kernel, boot and privileged runtime; OPlague owns device and driver evidence; Reaper owns general policy and typed application orchestration.
- All audio and DSP functionality belongs exclusively to VentuSample.

## File Integrity contract

`pytyliki-workbench-cli --files compare --left PATH --right PATH [--max-rows N]`

The implementation uses fixed 4 KiB buffers, reads both inputs in binary read-only mode, scans the complete streams, caps only the number of displayed differences and records unequal file lengths explicitly. It does not patch or overwrite either input. The Workbench UI provides a two-file picker and routes both paths as separate process arguments.

## Effect and maturity policy

- Inspection and reporting are read-only.
- Output-producing functions require an explicit destination and are separate from input inspection.
- Filesystem, process, namespace, driver, boot, scheduler and privileged controls are not made executable by a catalogue entry.
- OPlague and DAK enforce their own review and approval gates for device/driver and OS operations.
- A `planned` entry remains disabled until its source, tests, platform contract and exact-head CI are present.

## Historical naming

The prior utility labels are retired from the active product, UI, executable and capability catalogue. The source recovery record retains only the minimum internal provenance needed to explain migration decisions. The old labels are not alternate apps, aliases or CLI commands.


# Integrated Workbench capabilities

The former standalone utility catalogue is retired. Its recoverable functions are assigned to eight application surfaces with new stable IDs and new display names. Historical utility labels are not product names, executable names, CLI switches or visible UI entries.

## Application surfaces

| Application surface | Canonical owner | Capabilities |
|---|---|---:|
| Process Observatory | Pytyliki | 14 |
| File Integrity | Pytyliki | 31 |
| Memory Insights | Pytyliki | 15 |
| Runtime & Boot | DAK / Mora System Control Center | 12 |
| IPC & Network Lab | Pytyliki | 7 |
| Security Posture | DAK / Reaper policy boundary | 6 |
| Device & Storage Evidence | OPlague | 8 |
| System Events | Pytyliki | 3 |

The complete machine-readable catalogue is [workbench-capabilities.v1.json](../catalogs/workbench-capabilities.v1.json). It contains 96 unique top-level capability IDs plus four nested supplemental actions. Eight top-level capabilities have existing/partial source-level implementation evidence: host health monitoring; memory pressure summary and swap pressure from the read-only telemetry engine; file comparison; file signature inspection; empty-file review; line-ending review; and BOM/control-byte inspection. The remaining 88 top-level entries are routed plans; all four supplemental actions are disabled plans and are not included in the top-level count.

## File Integrity — implemented slices

The Workbench provides:

```text
pytyliki-workbench-cli --files compare --left PATH --right PATH [--max-rows N]
pytyliki-workbench-cli --files inspect --path PATH
```

The comparison API uses fixed 4 KiB buffers, opens inputs in binary read-only mode, scans both complete streams, reports differing offsets and handles unequal lengths explicitly. Displayed rows are capped at 10,000; the default UI preview is 64.

The inspection API reads a bounded prefix for common file signatures and scans the full stream for byte count, CRLF/LF/CR line endings, BOM, NUL and other control bytes. It recognises only the signatures explicitly listed in source; it does not fully parse executable formats or prove publisher authenticity.

Both operations are read-only. They do not patch, repair, rename, delete or overwrite the input. The desktop UI exposes **Compare files…** and **Inspect file…**; both input paths are passed as separate arguments with no shell invocation.

## Memory Insights — implemented telemetry slice

The existing host telemetry engine is now the Memory Insights surface in the same Workbench. It provides bounded CPU, RAM and swap samples, load average and process count where available, p95 summaries and configurable threshold alerts. The desktop action runs three local samples and writes the report into the output view. The module is read-only and does not change scheduling, clocks, firmware, cooling or devices. Linux exposes load average and per-source interrupt evidence; Windows reports only the counters available from its platform adapter. See [Memory Insights](MEMORY_INSIGHTS.md) for the complete contract.

## Effect policy

- Inspection and reporting are read-only.
- Mutating filesystem capabilities are represented as preview-only or explicit-output operations.
- Namespace, sandbox, service, boot, scheduler, permission and kernel controls do not execute from the Workbench capability catalogue.
- Device, storage and driver evidence belongs to OPlague; DAK owns kernel and privileged runtime enforcement.
- The catalogue's `planned` entries remain disabled until source, tests, platform support and exact-head CI exist.

## Maturity and retirement

Historical names have been removed from the active Workbench catalogue and standalone executable surface. Provenance is retained in the central migration register as audit metadata; it does not create parallel products. No individual planned row should be presented as a shipped feature.

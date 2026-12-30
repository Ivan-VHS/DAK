# Memory Insights

**Application surface:** Pytyliki Workbench → Memory Insights  
**Execution:** local, read-only host telemetry; no elevated privileges

Memory Insights collects bounded CPU, RAM and swap samples and reports memory pressure, load averages, process count, interrupt counters where available, percentile summaries and configurable threshold warnings.

## Desktop workflow

The desktop action runs a short three-sample session at a bounded interval and writes the result into the Workbench output view. It uses the platform adapters in `tools/memory_insights.py`; the module is bundled into the Windows desktop release.

## CLI for diagnostics and repeatable capture

```sh
python tools/memory_insights.py --count 10 --interval 1
python tools/memory_insights.py --count 60 --interval 1 --format jsonl --output reports/session.jsonl --report reports/session-summary.json
python tools/memory_insights.py --cpu-limit 85 --memory-limit 88 --swap-limit 20 --report reports/policy.json
```

The report schema is `pytyliki.telemetry-analysis.v1`. It includes a non-identifying host profile ID, sample statistics, p95 estimates, configurable threshold alerts and explicit collection limits. The profile ID is a hash of platform and processor-class metadata; it does not include account name, hostname or network addresses.

Linux reads `/proc/stat`, `/proc/meminfo`, `/proc/loadavg`, process-directory entries and `/proc/interrupts` when readable. It reports the aggregate interrupt count and five largest per-source counters. Windows reads system CPU times and memory counters through Win32; interrupt-source details, process count and load average are unavailable in that adapter. The first sample has no CPU percentage because a delta is not yet available. Per-process accounting, hardware sensors, fan/clock controls and system tuning are outside this read-only application.

The application does not change processor, scheduler, firmware, cooling, affinity or devices. Output files are written only when the caller explicitly supplies an output path to the CLI; the desktop workflow uses no output file.

## Verification

```sh
python -m unittest discover -s tests -p "test_memory_insights.py" -v
```

Copyright and licensing remain governed by the repository's MIT LICENSE.

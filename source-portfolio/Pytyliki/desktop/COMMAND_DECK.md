# Pytyliki Workbench — Folder Command Deck

**Purpose:** inspect processor identity/topology/ISA and run repeatable, bounded CPU, memory and numerical measurements through the native C11 Workbench backend.

**Maturity:** Tkinter desktop frontend over the supported C11 CLI; legacy Win32 GUI source remains excluded from the default build.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Select an inspection/measurement operation | Processor profile, ISA evidence, CPU suite, memory suite, matrix/numerical suite and report history |
| **Center — Context Workbench** | Configure and preview a bounded run | Repeat count, selected suite, host/build profile, warm-up, workload bounds and explicit command |
| **Right — Live State, Schema & Execution Log** | Preserve measurement provenance and errors | CPU identity, logical topology, memory, ISA evidence, run duration, checksums and `pytyliki.report.v1` output |

## Capability Index

- **Processor profile:** read-only identity, logical topology, memory and reported ISA capabilities.
- **ARM ISA evidence:** NEON/ASIMD, ARM AES and SVE process usability are reported separately from unknown hardware evidence when the OS provides `AT_HWCAP`.
- **Bounded measurements:** CPU, memory and numerical workloads with a warm-up and repeat range of 1–10.
- **Result envelope:** versioned JSON report with host identity, configuration, statistics and checksums.
- **Memory primitives:** checked views, slices, arenas and pools with explicit bounds/caller-owned lifetimes.
- **Source diagnostics:** inspect source and report diagnostics; no silent compile/run/rewrite of inspected input.

## Context Workbench

Expose the exact command, suite, repeat count and workload settings before launch. Keep one warm-up separate from measured passes. A comparison must bind each result to the recorded host, build, workload and repeat configuration; never convert one host's result into a universal ranking.

## Live State, Schema & Execution Log

- **Observed:** processor/OS-reported capabilities, suite measurements, checksums and captured host/build metadata.
- **Derived:** summaries and statistical aggregates computed from the recorded runs.
- **Pending:** a qualified hardware-tuning or device-control service; this workbench does not implement one.
- **Unknown:** unsupported ISA, hidden HWCAP, missing provider counters and measurements not taken during the current run.

## Safety and hardware boundary

Processor discovery never changes registers, affinity, scheduling, clocks, voltage, firmware or devices. Embedded MMIO/DMA examples use fake/test backends only. ISA detection does not execute the corresponding vector instructions. No process or system limit is silently altered.

## Verification status

Build the supported `pytyliki-workbench-cli`, then run `--profile --json` and `--suite --repeat 3 --json`. Run native CTest separately. The excluded legacy GUI and historical all-command CLI are not the supported Workbench backend.

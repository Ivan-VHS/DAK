# Pytyliki — Ecosystem Boundary Contract

**Status:** architectural boundary policy, 2026-12-16. This document defines ownership and exchange rules; it does not claim that every cross-project adapter is implemented.

## Product responsibility

Pytyliki owns host hardware characterization and reproducible performance evidence. Its core job is to capture machine facts, run bounded workloads under a versioned runbook, and produce receipts that explain what was measured and under which conditions.

## Pytyliki owns

- CPU topology, instruction-set and cache/platform inventory within supported host APIs.
- Bounded CPU, memory, and numerical workload execution.
- Measurement methodology, warm-up/repetition policy, validity checks, and result comparison.
- Machine-readable evidence receipts with host snapshot, workload identity, tool version, timing source, and limitations.
- CLI and Workbench projections over the same measurement services.

## Pytyliki does not own

- Device driver installation, update, enable/disable, or recovery — OPlague owns controlled driver lifecycle workflows.
- Kernel, driver ABI, scheduler, or operating-system policy — DAK owns those platform contracts.
- Audio DSP, sample generation, routing, or music-production workflows — VentuSample is the sole audio-domain owner.
- General compiler/language semantics — Reaper owns those.
- Merge queues and GitHub repository automation — SAM owns those.

## Approved integration boundaries

| Peer | Permitted exchange | Must not be inferred |
|---|---|---|
| OPlague | Versioned host snapshots or processor capability evidence with provenance | A benchmark score does not certify a driver or device as compatible |
| DAK | Platform capability facts and stable host identifiers | A user-space measurement does not prove kernel or ABI support |
| Reaper | Optional Reaper bindings for stable measurement APIs | A language binding does not own benchmark semantics |
| VentuSample | Optional, bounded audio-host capability facts | Pytyliki does not become an audio engine or plugin host |

These are permitted contract directions, not claims that every connector is currently present.

## Evidence contract

A measurement is valid only with enough context to interpret and reproduce it. Receipts should identify the machine snapshot, workload and parameters, tool/build version, timing source, run count, warm-up policy, resource limits, and validity warnings. Comparisons must reject incompatible receipts or explain the incompatibility; a single score must not conceal different workloads or host conditions.

## Cross-repository rules

1. Export versioned facts and evidence, not internal benchmark implementation details.
2. Distinguish observed hardware facts, derived capability conclusions, and measured performance.
3. Preserve units, uncertainty, source attribution, and validity notes.
4. Treat missing, stale, or unsupported host data as unknown rather than silently substituting defaults.
5. Do not let consumers rewrite Pytyliki's measurement history or treat receipts as a universal hardware certification.

## Change acceptance

A cross-project change is ready only when the measurement contract is versioned, workloads remain bounded, results are reproducible within documented limits, incompatible comparisons are rejected, host-specific behavior is tested, and benchmark evidence remains distinct from device compatibility and OS capability decisions.

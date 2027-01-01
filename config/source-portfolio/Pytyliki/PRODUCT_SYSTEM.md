# Product System

## Product identity and main application

**Pytyliki** is a hardware-characterization and performance-evidence laboratory. **Pytyliki Workbench** is the primary application for host inventory, controlled probes, benchmark plans, measurement results, receipt comparison and export. It measures and explains a host; it is not an OS, compiler, audio workstation or privileged system controller.

## Complete stack

```text
Pytyliki Workbench — inventory, runbooks, results and evidence review
  ├─ Host / CPU inventory
  ├─ Probe and diagnostics console
  ├─ Benchmark runner
  └─ Receipt comparison and export
Application services — orchestration, profiles, result validation
Measurement framework — clocks, affinity, warm-up, repetitions, statistics
Domain engines — Atlas, Probe, Gauge, Runbook, Receipt, Compare
Platform adapters — OS / CPU / memory / cache / topology observations
Data contracts — hardware-profile.v1, benchmark-run.v1, evidence receipts
Helper tools — CLI, fixture builder, verifier and report renderer
```

## Ownership and design

Measurement owns timing, workload lifecycle, affinity and statistical aggregation. Platform adapters record the source for every fact. Receipt storage preserves inputs, environment, versions, limits and hashes. The Ivan-VHS UI uses black / white / yellow tokens; measurements always show units, sample counts, validity, timing source and limitations. Charts never compare incompatible workloads as if they were equivalent.

## Boundaries and completion

VentuSample owns all audio/DSP; Reaper owns compiler semantics; DAK owns privileged OS/kernel policy; OPlague owns supported device/driver changes. Pytyliki provides versioned evidence, not privileged dependencies. A workload is release-ready only with bounded plans, clock source, warm-up/repetition policy, cancellation, validity tests and reproducible receipts.

## Application access and writable work

Pytyliki Workbench is **not read-only**. It MUST support creating and saving benchmark runbooks, workload presets, measurement sessions, result receipts, comparison sets, operator notes and exported reports in its own workspace. Host CPU/ISA inventory and sensor/provider readings remain read-only observations; that describes those inputs, not the application. Workload execution and thread placement use explicit bounded controls, while global hardware tuning remains outside Pytyliki's authority. A missing persistence workflow is a product-completeness gap, not a reason to classify the Workbench as read-only.

Normative access rule: [Universal Application Access Policy v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/APPLICATION_ACCESS_POLICY_V1.md) applies to this product and every application across the Ivan-VHS ecosystem. Every application must have meaningful writable application-owned state; `read-only` is operation-level only.
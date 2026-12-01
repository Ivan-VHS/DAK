# VHS ECOSYSTEM 2035 — Feature Portfolio

This file is the canonical cross-repository portfolio for the first 50 proposed
capabilities. It assigns each capability to the repository whose domain owns
the behavior. Shared infrastructure is introduced through explicit, versioned
contracts rather than by making every project depend on one runtime.

## Adoption status

The six pilot capabilities below have been added to the branch
`feat/vhs-2035-feature-seed`. Their tests are authored and wired into the
projects' test/build definitions, but have **not yet been executed in this
change session**. Their status must not be interpreted as a passing CI result.
The remaining 44 capabilities are planned and are not implemented by this
portfolio document.

Each repository's `federation/vhs-feature-adoption.v1.json` records local
ownership, the implementation module and the corresponding tests.

## Pytyliki — processor and hardware workstation

| ID | Capability | Purpose | Status |
|---|---|---|---|
| PYT-01 | Benchmark Regression Gate | Compare existing benchmark summaries using median and MAD noise floors; surface likely regressions without running workloads. | Pilot added; validation pending |
| PYT-02 | CPU Topology Drift Map | Compare core, package and NUMA topology snapshots across boots and firmware changes. | Planned |
| PYT-03 | Memory Latency Heatmap | Render bounded latency samples by region and access pattern, preserving raw measurement provenance. | Planned |
| PYT-04 | SIMD Dispatch Explainer | Explain why a workload selected a given scalar/SSE/AVX implementation from detected CPU and OS state. | Planned |
| PYT-05 | Cache Locality Probe | Estimate locality and cache-line reuse from explicitly bounded synthetic access patterns. | Planned |
| PYT-06 | NUMA Affinity Preview | Preview CPU and memory-node placement without changing process affinity. | Planned |
| PYT-07 | Thermal Throttle Correlator | Correlate externally supplied clock, temperature and benchmark records without changing power policy. | Planned |
| PYT-08 | Hardware Capability Snapshot Diff | Produce a structured, privacy-aware diff of CPU, memory and instruction capabilities between captures. | Planned |
| PYT-09 | Workload Energy Envelope Estimator | Estimate a bounded energy interval from declared power samples and workload duration, marking missing inputs unknown. | Planned |

## Reaper — language, compiler and developer tooling

| ID | Capability | Purpose | Status |
|---|---|---|---|
| REA-01 | Semantic Change Impact Planner | Find downstream typed-IR/dataflow dependents of changed semantic nodes and emit a deterministic invalidation order. | Pilot added; validation pending |
| REA-02 | Effect-Flow Audit | Trace IO, allocation, hardware and concurrency effects across calls and module boundaries. | Planned |
| REA-03 | ABI Surface Diff | Compare exported symbols, calling conventions, layouts and versioned ABI contracts. | Planned |
| REA-04 | Borrow/Region Lifetime Trace | Explain borrow and region ownership paths, including the exact edge where a lifetime constraint fails. | Planned |
| REA-05 | Deterministic Replay Capsule | Package source revision, inputs, seed, runtime flags and environment facts for a replayable execution. | Planned |
| REA-06 | Compile-Time Cost Attribution | Attribute front-end, optimization and code-generation costs to source modules and passes. | Planned |
| REA-07 | Plugin Capability Proof | Check requested plugin effects against declared grants before a plugin can be admitted. | Planned |
| REA-08 | Cross-Module Cycle Forecast | Predict newly introduced module cycles before a dependency change is accepted. | Planned |
| REA-09 | IR Optimization Explain Trace | Show which optimization fired, its preconditions and the before/after IR fragments. | Planned |

## OPlague — device and driver evidence workbench

| ID | Capability | Purpose | Status |
|---|---|---|---|
| OPL-01 | Device Snapshot Delta Atlas | Compare integrity-checked device snapshots as privacy-preserving metric deltas without inferring a health verdict. | Pilot added; validation pending |
| OPL-02 | Driver Provenance Chain | Link inspected package metadata to hashes, source locators, signer evidence and capture history. | Planned |
| OPL-03 | Hardware ID Conflict Neighborhood | Group ambiguous hardware-ID matches and expose conflicting evidence instead of choosing a driver. | Planned |
| OPL-04 | Device Resource Overlap Timeline | Visualize resource-range conflicts across snapshots and preserve capture times. | Planned |
| OPL-05 | Firmware-Version Drift Watch | Track firmware-version observations with source confidence and explicit unknown states. | Planned |
| OPL-06 | Driver Package Policy Matrix | Compare package metadata against OS, architecture and declared policy constraints without installing it. | Planned |
| OPL-07 | Evidence Expiry & Freshness Monitor | Flag aged observations according to source-specific freshness windows. | Planned |
| OPL-08 | Recovery Readiness Matrix | Summarize available restore evidence, backups and missing prerequisites without performing recovery. | Planned |

## VentuSample — procedural sample generation and offline DSP

| ID | Capability | Purpose | Status |
|---|---|---|---|
| VEN-01 | Windowed Stereo Phase Watch | Measure first-pair channel correlation per bounded window and flag anti-phase sections without modifying audio. | Pilot added; validation pending |
| VEN-02 | Transient Shape Fingerprint | Describe attack, decay and spectral flux around detected transients for repeatable sample comparison. | Planned |
| VEN-03 | Spectral Motion Envelope | Track spectral centroid, rolloff and band energy across render windows. | Planned |
| VEN-04 | LUFS Target Match Planner | Estimate gain and limiting changes needed to approach a target loudness while preserving peak constraints. | Planned |
| VEN-05 | Preset Morph Trajectory | Preview a deterministic parameter path between two presets and identify discontinuities. | Planned |
| VEN-06 | Render Determinism Seal | Bind seed, parameters, engine version and output digest into a verifiable render record. | Planned |
| VEN-07 | Sample Pack Similarity Atlas | Compare pack fingerprints to find near-duplicates and complementary content. | Planned |
| VEN-08 | Modulation Dependency Map | Visualize parameter and modulation influence paths before rendering. | Planned |

## DAK — Duck OS policy and system foundation

| ID | Capability | Purpose | Status |
|---|---|---|---|
| DAK-01 | Deadline Admission Guard | Evaluate bounded implicit-deadline task utilization against an explicit CPU capacity budget; policy only, not scheduler enforcement. | Pilot added; validation pending |
| DAK-02 | Capability Lease Expiry | Attach bounded lifetimes to delegated capabilities and define deterministic expiry behavior. | Planned |
| DAK-03 | Boot Checkpoint Explorer | Inspect ordered boot checkpoints and identify the earliest failed or missing stage. | Planned |
| DAK-04 | Memory Pressure Forecast | Estimate future pressure from bounded allocation windows and declared reservations. | Planned |
| DAK-05 | IPC Backpressure Predictor | Identify queue saturation risk from producer/consumer rates and queue capacity. | Planned |
| DAK-06 | Power-State Budget Planner | Compare declared device power-state requests against a system-level budget. | Planned |
| DAK-07 | Snapshot Restore Dry-Run | Validate snapshot schema, checksum, compatibility and restore prerequisites without changing disk state. | Planned |
| DAK-08 | Per-App Input Latency Budget | Account for input-to-frame latency budgets by application and expose overruns. | Planned |

## Kaskad — mathematical research and evidence environment

| ID | Capability | Purpose | Status |
|---|---|---|---|
| KAS-01 | Proof Frontier Planner | Order claims whose dependencies are mature enough for the next review action without upgrading proof status. | Pilot added; validation pending |
| KAS-02 | Claim Assumption Impact Map | Trace which dependent claims require reassessment when an assumption changes. | Planned |
| KAS-03 | Counterexample Scope Explorer | Record the exact domain and assumptions under which a counterexample invalidates a statement. | Planned |
| KAS-04 | Dimensional Consistency Auditor | Check declared physical dimensions and units in formulas and computational examples. | Planned |
| KAS-05 | Crosswalk Divergence Detector | Find mismatches between canonical claims and classical-mathematics comparison records. | Planned |
| KAS-06 | Evidence Reproducibility Capsule | Bundle code revision, vector set, parameters and output digests for repeatable computational evidence. | Planned |
| KAS-07 | Hypothesis Maturity Gate | Require explicit scope, assumptions, falsification conditions and evidence links before review. | Planned |
| KAS-08 | Proof Dependency Heatmap | Rank claims by dependency centrality and review blockage, without treating graph position as truth. | Planned |

## Integration contract

- Identifiers are stable and repository-prefixed: `PYT`, `REA`, `OPL`, `VEN`,
  `DAK`, and `KAS`.
- A feature is implemented only when its code and focused tests exist. It is
  validated only after the relevant build/test workflow reports success.
- A diagnostic score is not a safety, compatibility or correctness verdict.
- A computational check is not a mathematical proof. Kaskad claim statuses
  remain unchanged unless the formal review process records new evidence.
- Hardware-facing operations remain read-only or policy-only until a separately
  reviewed backend, permission boundary and rollback strategy are implemented.
- Cross-repository integrations use versioned schemas and explicit provenance.
  No project silently installs dependencies, executes untrusted plugins or
  sends telemetry over a network.

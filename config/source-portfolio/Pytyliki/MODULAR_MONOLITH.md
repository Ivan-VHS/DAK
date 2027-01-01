# Pytyliki — Modular Monolith Contract

**Status:** target architecture and migration gate; not a claim that every item is already implemented.

## Product boundary

Pytyliki is one hardware-characterization and performance-evidence product. Its portable measurement core is authoritative; CLI, Workbench, reporting and host-specific probes are adapters over that core. It is not an OS, general utility warehouse, compiler, audio workstation or privileged device controller.

## Canonical in-process modules

1. **Host Model** — immutable CPU, cache, ISA, topology and platform facts.
2. **Probe** — bounded, source-attributed observations; unknown values remain unknown.
3. **Measurement Engine** — workload execution, clocking, affinity, warm-up, sampling and cancellation.
4. **Runbook** — versioned workload and resource policy.
5. **Receipt** — reproducible inputs, environment, tool version, validity and result evidence.
6. **Comparison** — compatibility checks and statistics over receipts.
7. **Adapters** — CLI, desktop Workbench, exporters and host integrations.

The module names are conceptual ownership boundaries, not a mandate to create extra libraries or processes. Keep one measurement implementation and one canonical result model.

## Monolith rules

- Ship one cohesive Pytyliki product and keep optional UI/CLI surfaces thin.
- Keep measurement semantics in the portable core; platform probes stay behind narrow adapters.
- Keep filesystem, presentation and export work outside bounded measurement execution.
- Do not add audio/DSP, compiler semantics, kernel policy or privileged device mutation here.
- Cross-repository exchanges use versioned artifacts such as `hardware-profile.v1` and `benchmark-run.v1`; never import peer private source.
- Preserve headless/offline execution and make host-specific capabilities explicit.

## Build and verification gate

The main build must compile the core and all supported adapters from one source graph. Required checks: core unit tests, deterministic statistical fixtures, bounds/cancellation tests, malformed-input fuzzing, schema compatibility, adapter contract tests and one end-to-end receipt comparison. A preview or UI test is not evidence that a measurement is valid.

## Migration sequence

1. Inventory tracked files and label each as canonical source, adapter, test, fixture, generated output, vendored material or deprecated candidate.
2. Map every executable entry point and build target to the modules above.
3. Merge duplicate measurement/result logic only after API, caller and fixture equivalence is proven.
4. Make adapters consume the same core API; retain compatibility shims where public behavior requires them.
5. Remove a duplicate only after its consumers, history, licenses and replacement tests are documented.

## Acceptance invariants

- One authoritative measurement model and receipt schema.
- Every workload is bounded, cancellable and attributable.
- Unknown facts are never fabricated.
- Repeated runs are comparable only when their workload and host constraints match.
- No source-level dependency on Reaper, Duck, OPlague or VentuSample internals.

# Environmental telemetry and measurement kernels for LCO

**Status:** architecture proposal · **Version:** 1.0.0 · **Date:** 2026-12-04  
**Scope:** bounded native measurement and numeric processing; no clinical or cryostat-control logic.

## Purpose

Pytyliki is the measurement and numeric-evidence layer for the Life Continuity Observatory (LCO). Its role is to turn explicitly supplied sensor samples into reproducible, bounded and explainable records. It does not claim to discover biological immortality or restore cryopreserved organisms.

Scientific definitions and epistemic limits are maintained in [Kaskad LCO v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/LIFE_CONTINUITY_OBSERVATORY_V1.md). The data-board service belongs to DAK; Reaper owns workflow policy.

## Proposed module boundary

Introduce an isolated environmental-observation module only after dependency and test impact analysis. It must not be merged into processor benchmarks, neuro suite, audio DSP or hardware-control code.

| Component | Responsibility |
|---|---|
| Sample adapter | Parse bounded, explicitly supplied sensor records; no implicit device scan |
| Clock normalizer | Retain event time, ingest time, clock offset and uncertainty |
| Unit registry | Validate dimensions and units; reject unknown or ambiguous conversions |
| Quality gate | Check calibration, range, missingness, duplicate identity and freshness |
| Thermal analytics | Calculate declared temperature gradients, exposure windows and trend summaries |
| Water analytics | Preserve synchronized laboratory measurements and compute declared derived quantities |
| Growth analytics | Estimate cell/population trends only for a declared model and valid time window |
| Evidence encoder | Emit deterministic, versioned records with input hashes and computation provenance |

## Measurement contract

Every numeric result includes value and unit; method/model identifier and version; original observation IDs; event-time and ingest-time windows; calibration identifier/status; uncertainty or explicit not-provided state; quality result and explanatory flags.

The module distinguishes measured, estimated, predicted and user-entered values. Missing, stale, invalid, saturated and below-detection-limit values remain distinct states.

## Native frame binding

The bounded transport form is specified by [Pytyliki Observation Frame v1](../schemas/pytyliki.observation-frame.v1.schema.json), with an explicit read-only source, clock domain and uncertainty, typed measurement values and UCUM units, calibration references, quality state, buffer ownership/lifetime and resource limits. This frame is a native adapter envelope; it does not replace DAK's LCO Observation v1 or define the scientific meaning of an LCO metric. Reaper performs domain validation and policy decisions.

## Domain requirements

### Thermal and material monitoring

Track temperature, pressure where supplied, thermal gradient, exposure duration, thermal-cycle count and sensor drift. Detect out-of-range or discontinuous series without automatically commanding a device. Report material-ageing indicators rather than promise a non-ageing mechanism.

Polypropylene (PP) and polyurethane (PU/PUR) are candidate materials only. Any material-performance record identifies exact grade, manufacturer data, specimen geometry, temperature range and test method. PUR foam research in cryogenic insulation does not prove that a polymer is fit for a primary cryogenic vessel. The primary vessel remains subject to certified cryogenic engineering and applicable standards.

### Synchronized water analysis

Retain the chain from sample collection to analysis: sample ID and collection time; temperature and pressure at collection; lab receipt and analysis times; pH, conductivity, turbidity, dissolved oxygen, salinity/ion composition and applicable contaminant/microbial assays; method, calibration, uncertainty and detection limits.

The module reports predicted phase conditions and uncertainty; it does not decide that contaminated water is universally unable to freeze. Ice denotes solid H₂O. A plant-derived phase-change medium has its own composition and material identifier.

### Low-light environmental sensing

Visible-light measurements, thermal infrared, radar and acoustic measurements are separate modalities. A zero-light visible image is not inferred from the absence of photons. Each modality reports its detection limits and false-positive/false-negative characteristics.

### Cell and population growth

Do not conflate cell counts, organism counts and human population totals. Each series defines subject, sampling frame, counting method, time window, growth model and confidence interval. Exponential growth is permitted only over a documented interval where assumptions are defensible.

## Resource and reproducibility limits

- Bound record count, sample count, memory use and processing time.
- Use checked arithmetic and explicit units; no silent overflow or implicit coercion.
- Keep deterministic output ordering and stable serialization.
- No network access, cloud telemetry or device actuation in numeric kernels.
- Preserve calibration and source metadata through every aggregation.
- Test boundary values, clock skew, unit mismatch, missing samples, duplicate IDs, NaN/infinity, integer overflow and replay determinism.

## Information-board output

Publish a read-only summary for the DAK/MORA panel: freshness, sensor health, water-sample lifecycle, thermal trend, ecological/cell-growth summary, uncertainty, quality flags and unresolved research claims. Unknown values are never converted into a favourable status.

## Implementation gates

1. Audit native module ownership and CMake targets before creating a new source directory.
2. Add schema fixtures and unit-registry tests.
3. Implement pure numeric functions with no sensor side effects.
4. Add deterministic evidence serialization and integration tests.
5. Keep clinical, consent and public-policy decisions outside this module.

This specification does not assert that the proposed module is implemented.

## Crystalline Pact / Alpha-Genesis measurement extension

The scientific concept register is maintained by [Kaskad — Crystalline Pact Alpha-Genesis v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md). Pytyliki implements only bounded measurement kernels that can be tested against reference samples.

### SASV computational profile

The proposed SASV kernels cover:
- timestamp ordering, allowed skew and sample-chain completeness;
- unit/dimension validation and checked conversions;
- calibration validity, range checks and detection-limit states;
- synchronized aggregation without silently joining incompatible aliquots;
- uncertainty propagation for declared calculations;
- deterministic PASS / FAIL / INDETERMINATE verdict assembly;
- stable serialization with provenance and source hashes.

PASS means only that the declared research-sample acceptance profile passed. It is not evidence of True Ice, not a medical safety judgment and not authorization to freeze or preserve a human.

### Floral-resonance research

Spectral features may be extracted only from supplied, calibrated and provenance-preserving measurements. The pipeline must support instrument blanks, plant-free controls, biomass-free controls, temperature-matched controls, heat-inactivated controls, replicate batches and blinded labels. Any classifier returns an experimental feature score with uncertainty; it cannot assert a quantum origin or a new element/substance.

### Thermation and biological metrics

For thermal profiles, preserve energy input/output, thermal boundary conditions, gradients, elapsed exposure and uncertainty. Do not treat heat as disappearing or automatically becoming material strength.

For cell and mitochondrial series, keep proliferation, viability, mitochondrial mass/mtDNA, respiration and network morphology as distinct measurements. Do not optimize a single count as a proxy for organism health.

### Resource and safety limits

The implementation remains pure numeric processing over explicitly supplied records. No body-temperature control, cryogen transfer, heater/valve actuation, clinical advice or human-enrollment decision is permitted. Before coding, audit current module ownership and add deterministic reference vectors, negative tests and held-out SASV samples.

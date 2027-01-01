# Environmental data sonification profile for VentuSample

**Status:** architecture proposal · **Version:** 1.0.0 · **Date:** 2026-12-04  
**Scope:** deterministic offline rendering of explicitly supplied, non-identifying LCO datasets.

## Purpose

VentuSample can provide an optional **offline sonification** surface for the Life Continuity Observatory (LCO): convert selected, normalized environmental time-series into reproducible audio artifacts that help analysts notice trends, periodicity, abrupt changes and sensor disagreement.

This extends the existing offline renderer and evidence/manifest pipeline. It is not a real-time environmental alarm, medical diagnostic, sensor driver, DAW host or replacement for charts and numeric reports.

## Input contract

The adapter accepts a bounded dataset with schema/version and dataset ID; observation timestamps and sampling interval; metric name, unit, valid range and normalization method; quality/uncertainty flags; source provenance and privacy classification; explicit mapping profile and deterministic seed.

It rejects missing units, ambiguous time bases, malformed records, unsupported values and non-finite numbers. Sensitive personal records, names, exact home coordinates and medical data are not accepted by default.

## Mapping and rendering

A versioned mapping profile translates one selected measurement dimension into an audio-parameter envelope. Multiple channels may be rendered only when the mapping is documented and interpretable. It preserves monotonic direction where claimed, missing/invalid sample markers, temporal ordering, normalization bounds, clipping indicators, and uncertainty metadata in the artifact manifest.

Audio transformations cannot rewrite scientific source values. Creative transformation is a presentation layer, not a measurement.

## Suitable LCO use cases

- Compare temperature and humidity trends over a selected time window.
- Hear periodic environmental cycles or abrupt data discontinuities.
- Distinguish a measured water-analysis series from a modelled phase-transition estimate.
- Compare sensor drift or missing-data periods.
- Create accessible audio summaries while retaining an equivalent visual/text report.

Water phase labels retain standard physical meaning: ice is solid H₂O. A plant-derived phase-change candidate is a separate material series. A sound preset cannot establish a phase transition or material property.

## Architecture fit

Reuse deterministic seed, offline buffer, audio-evidence and versioned-pack mechanisms. Add an isolated dataset-to-control-envelope adapter; do not add live polling, microphone capture, ambient listening, network telemetry or background recording. The Qt UI may select a dataset and mapping profile, but rendering remains a user-initiated offline job.

The exported pack manifest records input dataset hash, source references, mapping-profile version, renderer version, sample rate, duration, seed, quality flags and output hashes. Original data is preserved unchanged alongside derived audio where licensing and privacy permit.

## Information-board integration

The MORA/LCO board may offer an explicit **Listen to selected trend** action. It always provides a chart/table alternative and states whether audio represents measured data, a derived estimate or a forecast. Sonification is explanatory media, never the system of record.

## Archive evidence binding

The renderer's existing pack.v2 manifest remains the canonical render/asset package. The companion [Audio Archive Evidence v1](../schemas/ventusample.audio-archive.v1.schema.json) links to that manifest by schema ID and SHA-256 and adds archive-oriented rights, lineage and replay verification metadata. It does not create a second renderer manifest or change the current DSP output contract.

## Verification plan

- Deterministic rendering from identical dataset, profile and seed.
- Rejection of malformed timestamps, units, NaN/infinity and oversized datasets.
- Preservation of missing-data markers and time order.
- Manifest round-trip and input/output hash verification.
- Privacy tests and confirmation of no background capture or live device access.
- Listening tests for interpretability, supported by objective chart comparisons.

The adapter is proposed only. Existing audio generation, DSP and mastering behavior remain unchanged until a reviewed implementation and its tests are merged.

## Crystalline Pact audio annotations

The concept register and scientific status are maintained in [Kaskad — Crystalline Pact Alpha-Genesis v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md).

VentuSample may render optional offline sound summaries of SASV and CP laboratory time-series: temperature/pressure history, conductivity, spectral intensity, thermal gradients, sensor disagreement and biological assay series. Each rendering must identify whether it represents a measured signal, derived metric, experimental feature or speculative concept tag.

The words `TRUE_ICE`, `FLORAL_RESONANCE` and `THERMATION` may be used as editorial labels only when the corresponding dataset's epistemic status is explicit. A sound cannot prove a phase, quantum effect, stored memory or biological preservation outcome. No automatic alarm, live sensor polling, microphone capture or body-monitoring route is added.

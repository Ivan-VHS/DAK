# ADR-0002: Deterministic DSP and pack compatibility

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** generator, DSP pipeline and exported packs

## Context

Seeded generation, offline processing and manifest exchange require repeatable behavior and stable numeric/file contracts.

## Decision

A render is defined by explicit seed, profile, parameters, variation index and algorithm version. Preserve sample rate, channel count, clipping, numeric limits, PCM16/WAV semantics and versioned pack metadata. Reaper exchange remains a metadata/manifest boundary and does not mutate exported audio assets.

## Consequences

Behavior-changing DSP edits require deterministic regression fixtures and a compatibility decision. UI or plugin changes must not silently alter core buffer semantics.

## Verification

Run seeded regression, PCM16/WAV round-trip, DSP kernel, clipping/bounds, manifest schema and Reaper pack-audit checks.

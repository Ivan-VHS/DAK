# VHS DSP Framework v1 — ownership and processing contract

**Workstream:** RPR-PYT-MIGRATION-2026 · **Track:** sample synthesis and mastering  
**Status:** target architecture; current C++/C DSP implementation is a compatibility baseline.  
**Product:** VentuSample · **Policy owner:** Reaper · **Kernel owner:** Pytyliki

## 1. Purpose

The VHS DSP Framework is the shared deterministic sample-processing layer for synthesis output, mastering, validation and pack generation. It is a logical cross-repository framework, not a reason to create a duplicate DSP implementation in every product.

The ownership model is:

| Layer | Canonical responsibility |
|---|---|
| Reaper | Musical recipes, SampleRole policy, MasterProfile, mastering graph order, variation decisions, deterministic seed derivation, pack-generation workflow |
| Pytyliki | Native AudioBuffer primitives, float64 DSP kernels, measurements, filters, saturation, dynamics, true-peak limiting, codecs and bounded serialization |
| VentuSample | Product composition, presets/workspace, UI, batch job submission, A/B workflow and pack delivery |
| vhs-core role | Canonical versioned pack schemas, stable IDs, provenance and manifest evolution |
| vhs-math role | Reusable numerical primitives and reference vectors; it does not own musical policy or pack schemas |

The existing repositories do not contain separate canonical vhs-core, vhs-math or vhs-dsp repositories. These names are treated as logical ownership layers until a repository owner and interface are explicitly established.

## 2. Core invariants

### Precision and storage

- The canonical offline processing path computes and accumulates in float64.
- Export conversion occurs only at the final serializer: PCM16, PCM24 or Float32.
- Fast or platform-specific kernels must be identified separately from the canonical deterministic kernel profile.
- Cross-machine bit identity requires fixed operation order, rounding behavior, denormal policy and deterministic implementations for transcendental/nonlinear functions. Where a target cannot provide that guarantee, the manifest records the declared numerical compatibility profile and tolerance instead of claiming byte identity.

### Non-destructive processing

- The dry render is immutable after synthesis.
- Mastering operates on a separate working/output buffer.
- Bypass of the complete chain returns the dry signal unchanged.
- A/B loudness matching is a monitor function; it must not rewrite the stored dry or mastered artifact.
- Export failure must not leave a partially written file marked as complete.

### Isolated deterministic streams

A master seed is split by stable domain tags. At minimum:

- pitch;
- envelope;
- noise;
- jitter;
- saturation;
- dither;
- master-stage variation.

Deriving or consuming values in one domain must not shift another stream. The PRNG algorithm, version, domain tag and derivation rule are part of the render recipe. Adding a new stream must not alter existing streams.

## 3. Typed processing model

The logical API contains these concepts:

- AudioBuffer: sample rate, channel count/layout, frame count, precision, capacity and interleaved/planar layout.
- SampleSpec: master seed, role, asset kind, tempo, duration, root note/frequency, bounded variation and selected master profile.
- SampleRole: Kick, Snare, Hat, Bass, Pad, Loop and Fx, with room for versioned extensions.
- AssetKind: OneShot, Loop, Texture and other explicitly versioned asset classes.
- MasterProfile: role-specific parameters and boundary policy.
- MasteringStage: named, ordered, bypassable processing contract with declared latency and parameter bounds.
- MasteringChain: deterministic ordered stages and a non-destructive run operation.
- HealthReport: finite-value count, sample peak, estimated true peak, RMS, DC per channel, zero-crossing rate, boundary discontinuity, correlation and applicable loudness measurements.
- PackManifest: stable pack/item identity, recipe version, seed derivation, file hashes, export format, dry/mastered health and provenance.

The concrete data layout and ABI belong to the Reaper/Pytyliki versioned contract. Do not expose compiler-specific C++ classes across the boundary.

## 4. Mastering pipeline

The default offline path is:

1. Validate shape, rate, channel layout, capacity and finite input.
2. Measure the dry buffer and keep it unchanged.
3. Apply role/asset-kind boundary policy.
4. Remove DC only when selected by the profile.
5. Apply optional high-pass/subsonic filtering; do not remove useful kick/808 fundamentals by default.
6. Apply role-aware tone shaping and bounded resonance correction.
7. Apply saturation with alias control (oversampling or an appropriate antiderivative method) and level compensation.
8. Apply dynamics with bounded attack/release, linked-channel behavior and explicit dry/wet.
9. Apply stereo policy and mono-compatibility check when relevant.
10. Apply a lookahead true-peak limiter with oversampled/interpolated detection.
11. Re-measure the result and fail or report if the declared ceiling is not met.
12. Serialize in the selected export format; apply dither only at the final integer quantization boundary.

A static global gain trim is a safety guard, not a substitute for a lookahead limiter. Sample peak and true peak are separate measurements and must not share one field.

## 5. Boundary policies

- OneShot: optional short cosine attack/release fades, preserving the first transient; fade values depend on sample rate and profile.
- Loop: do not apply independent start/end fades. Use seam analysis, a bounded equal-power crossfade where needed, loop-length/beat validation and continuity checks.
- Texture/Pad: longer release and conservative dynamics; stereo processing remains subject to correlation and mono checks.
- Fx: profile-selected DC, transient and tail handling.

A generic micro-fade must never be applied to every asset kind.

## 6. Loudness and health analysis

- Always report finite-value failures, sample peak and true peak.
- Report RMS and crest factor; for one-shots also report an attack-window RMS or transient-window statistic.
- Integrated LUFS is reserved for loops/long material that provides a meaningful measurement interval. Do not use integrated LUFS as the only normalization target for a very short kick, snare or hat.
- Short-sample pack matching uses a role-specific combination of peak, true peak, attack-window RMS and crest factor.
- Report zero-crossing rate and boundary continuity as diagnostics, not as universal quality scores.
- Stereo reports include correlation and mono-fold-down level change when the asset has multiple channels.

## 7. Role-aware profile defaults

| Role | Default policy focus |
|---|---|
| Kick | Preserve fundamental and transient, control true peak, avoid destructive sub filtering |
| Snare | Preserve attack/body, manage ringing and harsh resonances, moderate parallel dynamics |
| Hat | High-pass unnecessary low content, control harsh upper band, avoid heavy compression |
| Bass | Stable low-frequency envelope, DC control, mono compatibility and moderate harmonic enhancement |
| Pad | Smooth spectral balance, longer release, conservative peak control and stereo checks |
| Loop | Musical length/grid validation, seam continuity and integrated loudness where measurement length permits |
| Fx | Preserve transient/tail character, remove unintended DC and use asset-specific fade policy |

Profiles are data/policy owned by Reaper. Numeric filters and meters are Pytyliki kernels. Profile changes are versioned and covered by before/after reference renders.

## 8. Pack generation and manifest

For each item:

1. Derive an item seed from the pack master seed and stable item index.
2. Derive independent domain seeds using versioned tags.
3. Render the dry buffer using the exact recipe and generator version.
4. Inspect dry health.
5. Process a separate working buffer through the selected mastering graph.
6. Inspect mastered health and verify the declared ceiling.
7. Serialize both artifacts or the explicitly selected export set.
8. Compute hashes after final serialization and record the result.

The manifest contract is owned by vhs-core. It should include:

- schema and generator versions;
- pack ID, role and asset kind;
- master seed, item seed and domain-stream derivation version;
- render recipe/profile IDs and hashes;
- sample rate, channel layout, frame count and export bit depth;
- dry/mastered asset names and SHA-256 digests where both are exported;
- dry/mastered health reports and warnings;
- deterministic kernel profile and compatibility/tolerance declaration;
- provenance of imported source assets.

Existing VentuSample pack v1/v2 remain immutable compatibility contracts. A future manifest that adds 64-bit seed streams, multiple export bit depths, dry/mastered pairs or new health fields must use a new schema version and a migration adapter.

## 9. Current baseline and migration gaps

The current VentuSample implementation already has useful offline mastering behavior: optional DC removal, a second-order high-pass, input trim, stereo-linked lookahead limiting, 2×/4×/8× windowed-sinc true-peak estimation and a final true-peak recheck. It also records sample peak, RMS, DC and gain-reduction information.

The current product buffer is float32, the current generator is implemented in C++20, and the transferred DSP compatibility layer is C11 under VentuSample. Existing pack v1/v2 export is PCM16 stereo. The current mastering documentation explicitly does not claim LUFS/R128, loudness range, dynamic EQ, reference matching, multiband compression, stereo widening or noise shaping.

Those are compatibility facts, not the target ownership model. Migration to Pytyliki must preserve existing sample outputs or establish an explicit versioned change with golden audio evidence. Do not copy the current kernels into Pytyliki while leaving a competing canonical copy in VentuSample.

## 10. Required verification

- Same recipe, seed and canonical kernel version produce stable deterministic output.
- Domain seed isolation: adding a noise draw does not change pitch/envelope/jitter outputs.
- Mastering never mutates the dry buffer.
- Full-chain bypass is bit-identical to dry.
- No NaN/Inf; channel/frame/stride/capacity and overflow bounds are enforced.
- True-peak ceiling is verified after limiting across randomized and adversarial signals.
- Partitioned processing matches whole-buffer processing within the declared exact/tolerance contract.
- Loop seam checks and one-shot fade checks use separate fixtures.
- Short one-shot tests use peak/true-peak/attack RMS/crest metrics, not integrated LUFS as the sole target.
- PCM16/PCM24/Float32 round-trip and final dither behavior are tested.
- Pack schemas reject malformed metadata and preserve v1/v2 compatibility.
- A/B level matching does not alter exported source material.
- Audio golden vectors and a curated listening set accompany material algorithm changes.

## 11. Delivery phases

### P0

- Typed AudioBuffer and checked buffer operations in Pytyliki.
- Deterministic PRNG/domain-separated seeds.
- Sample peak, true peak, RMS, DC and non-finite health validation.
- Non-destructive mastering buffer and dry bypass.
- Lookahead true-peak ceiling verification.
- Pack-generation request/result contract and manifest compatibility adapter.

### P1

- Role-aware profiles, boundary policies and A/B monitoring.
- Saturation with alias control, dynamics and stereo/mono checks.
- PCM16/PCM24/Float32 export and deterministic final dither.
- Pack variation deduplication and full provenance.
- Reaper-owned mastering graph and recipes integrated with VentuSample.

### P2

- Reference-spectrum matching, dynamic resonance correction and multiband processing.
- Additional plugin/export adapters after native kernel parity and platform tests.
- Qualified real-time processing only after a separate bounded-latency and allocation-free callback milestone.

## 12. Non-goals

This document does not claim a real-time DAW engine, plugin host, audio driver, hardware acceleration, LUFS compliance, cross-platform bit identity, or a production Pytyliki DSP implementation. Each requires a separate capability and test evidence.

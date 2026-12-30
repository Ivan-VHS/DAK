# Audio Archive Evidence v1

**Contract:** `ventusample.audio-archive.v1`  
**Status:** offline audio provenance schema and architecture; current C++20 DSP implementation remains in place.

## Domain boundary

This contract preserves deterministic audio assets, source rights, project parameters, rendering provenance and verification results. It does not expand VentuSample into a biosignal platform, voice identity system, medical recorder, real-time DAW, cloud audio host or consciousness archive.

## Record requirements

Each archived asset records:
- container, codec, sample rate, channel count, frame count and bit depth;
- renderer and DSP revisions;
- deterministic seed and a hash of the full parameter set;
- offline render timestamp and platform identity where relevant;
- project/preset identity and ordered operation-log hash;
- source asset hashes, license/permission state and attribution;
- output file hash;
- replay/comparison status, method and explicit tolerance policy.

A matching seed alone does not guarantee identical output across platforms, compilers or DSP versions. Exact matching and tolerance-based matching are separate outcomes. The verification record must declare sample alignment, numerical metric, allowed error and any normalization performed.

## Language and implementation routing

Reaper owns project, preset, genre, session and render orchestration. Pytyliki is the target for future shared bounded native mechanisms. The existing C++20 DSP core remains the declared domain exception until a Pytyliki replacement demonstrates numerical, audio and output parity under the repository's migration policy. Do not mass-port or delete it as part of schema adoption.

## Qualification gates

- schema and malformed-input tests;
- hash and operation-log integrity;
- deterministic replay with pinned seed, parameters and engine revision;
- exact comparison where the toolchain supports it;
- documented tolerance tests where floating-point differences are expected;
- clipping, non-finite sample, channel-layout and frame-count boundaries;
- license and attribution completeness;
- regression checks against current golden audio fixtures.

Archive validity does not assert artistic quality. Loudness, peak and spectral metrics are descriptive measurements, not universal quality scores.

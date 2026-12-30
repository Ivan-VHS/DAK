# Structural consolidation profile — VentuSample

**Status:** planned adoption profile; no change to render semantics is claimed by this document.  
**Canonical method:** SCJA-1 in DAK, docs/STRUCTURAL_CONSOLIDATION_STANDARD_V1.md. Merge the canonical DAK standard before adopting this cross-repository reference.

## Ownership map

| Area | Canonical owner | Consolidation rule |
|---|---|---|
| Seeded pattern generation and variation | Generator | Keep one deterministic source for PRNG initialization and pattern selection. |
| Offline DSP effect graph | Stochastic router | Reuse graph primitives only when serial/parallel routing, trigger timing and feedback semantics are identical. |
| Sample import/chop/resampling | Media boundary | Centralize bounds checks while preserving source rate, channels, slices and semitone mapping. |
| PCM/WAV export | Export boundary | One authoritative serializer per supported PCM format and manifest version. |
| Genre profile and quality report | Genre contract layer | Keep profile scoring and report sidecars versioned and separate from pack payloads. |
| Reaper pack exchange | Manifest boundary | Export versioned metadata and assets; the consumer validates metadata without mutating WAV files. |

## Required actions

1. Inventory repeated DSP primitives and format guards. Do not merge effect nodes merely because they share an interface if their ordering, trigger or signal-flow semantics differ.
2. Preserve deterministic seeds, variation indexes, channel/sample ordering and render parameters through every consolidated stage.
3. Keep offline rendering distinct from real-time playback, DAW plugin hosting and device access.
4. Preserve PCM16 output semantics, sample rate, channel count, peak/RMS metadata and the distinct pack v1/v2 manifest contracts.
5. Aggregate reports without dropping per-file source identity, tonal metadata, genre profile version or uncertainty.
6. Reuse Reaper exchange through the versioned pack contract; do not move private generator/DSP internals into the consumer.

## Acceptance evidence

- Existing seeded renders and reference WAV metadata remain deterministic.
- Tests cover malformed/truncated PCM, channel boundaries, slice edges, resampling, peak guarding and serial/parallel routing.
- Schema validation covers each supported pack/report version; a field migration is versioned and backward-compatible.
- Audio comparisons state sample format, rate, channels, workload and error/tolerance method.
- The Qt desktop and portable DSP build checks are reported separately; unavailable SDK evidence is not presented as a successful desktop build.

Compactness must never change sample content, timing or the order of DSP operations.

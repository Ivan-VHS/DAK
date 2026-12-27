# VentuSample — ADP repository boundary

**Canonical domain:** audio generation, DSP, sample production and offline rendering.

## Owns
- Audio-domain algorithms: generation, chopping, resampling, processing, routing and analysis.
- Musical timebase, sequence and arrangement behavior.
- Offline audio rendering, sample-pack manifests, presets and creative-session contracts.
- Audio-specific plug-in and sample workflows.

## Does not own
- General-purpose language semantics and cross-project routing (Reaper).
- Generic processor inventory and benchmark infrastructure (Pytyliki).
- Device/driver package evidence (OPlague).
- OS kernel, system device lifecycle or canonical MORA shell (Duck OS).
- Fleet auto-merge automation (SAM).

## Permitted collaboration
- Provide the versioned `RPR-FED-005 / ventusample.audio` backend contract to Reaper for typed orchestration and capability-gated offline work. VentuSample remains the sole owner of audio algorithms, DSP graphs, rendering, presets and audio state.
- Reaper may consume shared language/work-routing policy, but those contracts do not transfer VENTU language semantics or audio implementation ownership.
- Consume Pytyliki generic numeric/native primitives only after ABI, numerical-parity and regression evidence.
- Publish sample packs and audio artifacts with explicit metadata, version and provenance.

## Prohibitions
- No real-time DAW, hardware-driver or cloud-service claims without separate implementation evidence.
- No copied general-purpose runtime or peer module tree.
- Other repositories must not host a competing audio-domain implementation; this repository remains the exclusive audio owner.

**Default:** audio logic stays here; integrations are explicit and versioned.

Canonical policy: https://github.com/Ivan-VHS/Reaper/blob/main/docs/ADAPTIVE_DISTILLATION_AND_DOMAIN_OWNERSHIP_V1.md

# CRATE Studio — eight-stage capability reconciliation

**Canonical application:** VentuSample CRATE Studio  
**Owner:** VentuSample  
**Scope:** sample-led production, groove, DSP, plugin catalogue, pack generation and verification.

**Recovery limit:** the surviving history preserves the V7–V14 wave labels but does not provide a reliable original stage-by-stage feature definition. This is an adapted plan from the current source and product contract, not a verbatim recovery of the old roadmap.

## Adapted application stages

| Stage | CRATE Studio area | Current source of truth | Maturity |
|---|---|---|---|
| V7 | Source Crate & Provenance | CRATE source import, pack manifests, source notes and bounded PCM16 WAV loader | Partial: source is user-selected; licence and rights are user-supplied, not independently certified |
| V8 | Chop Bench & Phrase Editing | Four-slice placement, semitone resampling, sample blend and bar-based phrase output | Implemented for the documented four-slice workflow; automatic transient slicing is not claimed |
| V9 | Pocket & Drum Room | BPM, swing, snare offset, triplet rolls, micro-humanization, seeded drum voicing | Implemented within documented ranges and the supported style profiles |
| V10 | Loop & Arrangement Grid | Seeded melody/bass/drum/one-shot targets and bar-based variations | Partial: full song timeline with verse/hook/bridge/automation lanes is not claimed |
| V11 | Texture Rack & Audio Suite | 66 registered Audio Suite processors and offline DSP API | Implemented catalogue and offline processors; the 66 entries remain distinct from the plugin and Quantum registries |
| V12 | Beat Router & Plugin Studio | Deterministic Stochastic Router, 20 built-in plugin registrations, plugin execution policy | Partial: reviewed in-process handlers only; arbitrary DLL/SO loading and VST/AU hosting remain disabled |
| V13 | CineForge & Pack Generator | CineForge offline deterministic media/scene packs, WAV assets and manifests | Implemented for its documented offline synthesis scope; not ML source separation or a physical room model |
| V14 | Mix Booth, Analysis & Pressing Plant | Peak/RMS/crest analysis, bounded offline spectrum tools, PCM16 WAV and pack-manifest validation | Implemented in documented scope; LUFS/EBU certification, true-peak certification and full multi-stem exports are not claimed |

## App integration

These capabilities are presented as one connected CRATE Studio route:

1. **Source Crate** — select and inspect the source file, preserve its original bytes and store user-provided provenance notes.
2. **Chop Bench** — place the supported slices, set pitch and source blend.
3. **Pocket Engine** — set BPM, swing, snare position, triplet roll and humanization.
4. **Drum Room** — generate and voice kick, snare, hats and percussion.
5. **Loop Lab** — build the supported sample, melody, bass and kit layers.
6. **Arrangement Grid** — render supported bar-based variations.
7. **Texture Rack** — apply the reviewed offline processors.
8. **Beat Router** — choose deterministic serial, parallel or hybrid offline processing.
9. **Mix Booth** — inspect the supported signal metrics and output guard.
10. **Pressing Plant** — export a new WAV and matching versioned pack manifest.

## Separate registries

The plugin ecosystem keeps these catalogues independent:

- **20** first-party built-in plugins;
- **66** Audio Suite processor descriptors;
- **133** Quantum Audio Engine module identities, implemented through a smaller reusable DSP-kernel set.

These counts must not be summed into a claim of 219 different DSP algorithms. Each registry has its own identifiers, dispatch path, tests and maturity.

## Non-goals and effect boundaries

- Offline rendering remains the supported execution model.
- Imported audio is untrusted data and must pass existing format, size, frame and channel bounds.
- A plugin manifest is metadata; only reviewed first-party handlers can execute.
- No arbitrary native library loading, background microphone capture, cloud upload, driver installation or live system audio routing.
- No automatic sample-rights clearance. The user supplies source and rights information.
- No neural text-to-audio, ML stem separation, physical room reconstruction, LUFS certification or full multi-stem export claim unless a separate implementation and conformance suite proves it.

## Jungelist-Massive catalogue recovery

The former seed work is folded into the current **CRATE Source Catalogue** and loop-family metadata. The surviving history does not contain the original asset collection, complete taxonomy, BPM/key annotations, licences or provenance. The catalogue therefore remains seed-only until those materials are recovered; no audio assets, rights or metadata are fabricated.

## Verification gates

Each stage requires source, parameter ranges, negative/bounds tests, deterministic fixtures where applicable, pack-schema tests and Windows/Linux build evidence for the supported app targets. A catalogue count or roadmap entry is not implementation evidence.

## Mix Booth integration

The read-only signal-analysis ABI is now exposed in the existing Qt desktop application. The **Mix Booth — анализ исходного WAV…** action loads the selected PCM16 WAV through the existing bounded loader and presents peak, RMS, crest, DC, Mid/Side, stereo-correlation and descriptive band-RMS metrics.

Integrated LUFS is requested only for the ABI-supported 48 kHz input. For other sample rates, invalid windows or failed gates the UI reports the metric as unavailable rather than inventing a value. The loaded source is freed after analysis and the source file is never modified.

The signal-analysis and numeric genre-profile APIs remain independent of the Qt UI; the app action consumes only the signal-analysis report. Automatic genre recognition is not provided.

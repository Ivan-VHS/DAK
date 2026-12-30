# VentuSample — deterministic render contracts and audio evidence

> Version: 1.0.0  
> Date: 2026-12-02  
> Status: offline audio-engine architecture proposal  
> Boundary: deterministic sample workstation, not a real-time DAW or plugin host

## 1. Target

Make every rendered sample pack reproducible from a complete, versioned render description. Keep the existing seed-driven generator, offline DSP graph, bounded PCM16 WAV workflow and versioned pack formats as the implementation base.

## 2. RenderPlan

Define a canonical render plan that records:

- render schema and engine version;
- selected profile and preset versions;
- root seed and deterministic sub-seed derivation rule;
- tempo, meter, phrase length and groove parameters;
- generator parameters and enabled DSP modules in execution order;
- module IDs, parameter defaults and automation/variation rules;
- source WAV digests and slice/resampling choices;
- output format, sample rate, channel layout and frame limit.

All stochastic choices derive from explicit seeds. Avoid hidden global random state, time-based defaults and order-dependent seed consumption. Changing one module must not silently reshuffle unrelated random streams; derive sub-seeds from stable module/role identifiers.

## 3. Deterministic processing graph

Represent offline processing as a typed, ordered graph with explicit node IDs, input/output formats, channel layout, latency, parameter ranges, state initialization and resource budget.

Each module declares:

- accepted sample formats and channel counts;
- parameter bounds and units;
- state reset behavior;
- finite-value handling;
- latency/delay and feedback bounds;
- deterministic seed requirements;
- clipping and headroom behavior.

Reject invalid graph connections before rendering. Do not allow undocumented feedback cycles or unbounded delay buffers.

## 4. Audio truth and measurement boundaries

Keep distinct metrics separate:

- sample peak;
- true-peak estimate and interpolation method;
- RMS and crest factor;
- DC offset;
- spectrum/centroid/rolloff;
- loudness metrics only when a named, validated algorithm and test vectors exist.

The current mastering contract does not establish LUFS/EBU R128 compliance. Do not add a loudness-compliance badge or claim. A sample-peak guard does not guarantee true-peak compliance. Every measurement records channel policy, windowing, oversampling/interpolation method, units and algorithm version.

## 5. Render manifest and provenance

Each pack manifest binds RenderPlan digest, engine/build identity, input source digests, generated WAV digests, format, sample rate, channels, frame count, analysis results and warnings. Preserve format-v1 compatibility while incrementing the schema for breaking changes.

A digest proves byte identity, not ownership or licensing. Imported sample provenance and user responsibility for source rights remain explicit.

## 6. Regression strategy

Build a golden render corpus with fixed seeds and bounded inputs:

- identical build + identical plan -> byte-identical output;
- different seeds -> controlled variation, not empty or malformed output;
- invalid parameters -> deterministic typed rejection;
- DSP graph limits -> clipping, feedback and memory bounds enforced;
- stereo invariants -> channel linkage and pan/phase behavior checked;
- WAV round-trip -> headers, frame counts and samples preserved;
- resampling -> expected pitch ratio and boundary behavior;
- analysis -> known reference signals with declared tolerances.

Cross-platform byte identity must not be promised until compiler, floating-point and DSP execution differences are controlled. Use tolerance-based comparisons for declared portable tests.

## 7. CRATE and workflow surface

Keep Crate/Chop/Pocket/Drum/Loop/Arrangement/Texture/Mix/Print as a production workflow over the offline engine. A UI room is not a DSP capability. Every control maps to a documented parameter, a real operation and an observable result.

## 8. Acceptance criteria

The proposal is implemented when RenderPlan serialization is canonical, sub-seed derivation is stable, modules expose parameter/format contracts, manifests bind exact inputs and outputs, and the golden corpus runs in CI. The work does not create a live audio engine, DAW, VST/AU host or automatic genre recognizer.

## 9. Multi-level audio workstation evolution

VentuSample is improved as a deterministic offline sample-making workstation. A polished screen is not evidence of an audio capability; the engine remains independent of Qt and every generated artifact remains reproducible from declared inputs.

| Level | Responsibility | Advancement gate |
|---|---|---|
| L0 — creative project model | profile, preset, tempo, meter, phrase and arrangement identity | versioned values and explicit units/ranges |
| L1 — source ingestion | bounded WAV parsing, channel mapping, slicing and resampling | malformed/truncated-file and format-boundary tests |
| L2 — deterministic variation | root seed, stable role/module sub-seeds and variation index | repeated plans reproduce; unrelated modules do not perturb each other |
| L3 — composition and routing | pattern, drum, bass, melody, loop and arrangement scheduling | timing, swing, phase and deterministic ordering fixtures |
| L4 — DSP kernels | filters, dynamics, saturation, delay, feedback and resampling | finite-value, clipping, latency, feedback and buffer-bound tests |
| L5 — offline render graph | typed node formats, channel topology, state reset and execution budget | reject invalid graph before processing; no hidden live or unbounded state |
| L6 — analysis and mastering | peak/RMS/crest/DC/spectrum and explicitly qualified loudness algorithms | reference vectors, declared tolerance and no unsupported compliance claims |
| L7 — WAV and pack exchange | PCM16 export, canonical manifests, provenance and Reaper read-only consumer | round-trip fixtures, schema compatibility and exact input/output digests |
| L8 — user experience | Crate/Chop/Pocket/Drum/Loop/Arrangement/Texture/Mix/Print workflows | every control maps to a real core operation and observable result |
| L9 — release and maintenance | portable core, optional Qt desktop, presets, docs and versioned artifacts | headless build, reproducible package and rollback evidence |

Preserve deterministic stream isolation. Cross-platform byte identity is a separate claim from same-build determinism and must not be promised until floating-point/compiler differences are controlled.

### Implementation waves

1. Establish canonical project/render descriptions and golden seed fixtures.
2. Harden source parsing, audio-buffer ownership and DSP parameter bounds.
3. Separate DSP kernels, offline orchestration and file/manifest adapters.
4. Complete headless core testing before expanding desktop workflows.
5. Bind every visible control to validated engine behavior and accessible feedback.
6. Ship packs with provenance, deterministic manifests and explicit format migration.

### VentuSample pull-request taxonomy

Use focused families: project, profile, source, slicing, seed, pattern, arrangement, DSP, render, mastering, analysis, WAV, pack, plugin, Qt/UI or release. Golden audio fixtures belong with the behavior they verify. A GUI PR must not silently change seed derivation, rendering order, audio precision or file format.

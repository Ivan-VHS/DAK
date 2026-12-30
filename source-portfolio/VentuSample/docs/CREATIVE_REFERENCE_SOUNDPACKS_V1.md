# Creative Reference and Sound Pack Foundry v1

**Status:** implemented in the C++20 offline core with a C11 analysis primitive and optional Qt 6 workflow.  
**Owner:** VentuSample / Domain & Integration Engineering.

## Product behavior

Creative Pack Foundry creates a self-contained offline sound package for one selected domain:

- **Game** — cinematic impacts, low-end events, rhythmic loops, risers, atmospheres, hybrid accents and tails.
- **Operating system** — startup/shutdown, notifications, warning/error/success, device connect/disconnect, progress, focus, selection and toggle cues.
- **Application** — click, confirm/cancel, save/export/import completion, hover, tab switch, menu open/close, search feedback and task completion.

The package can contain generated music, three separately rendered musical stems, MIDI events, musical one-shots and a domain-specific CineForge SFX set. Each CineForge asset exports Dry, Wet, Attack, Body and Tail layers; Attack/Body/Tail are synthesis stems, not source-separation estimates.

## Generation modes

| Mode | Behavior |
|---|---|
| Parameters | Uses the style, tempo, key, scale, timbre, duration, sample rate, variation count and seed entered in the UI. |
| Random | Chooses a bounded style and parameter profile from a local deterministic random stream. Seed 0 requests a fresh seed; a non-zero seed makes the random selection reproducible. |
| Reference | Analyses a selected PCM16 WAV, adapts tempo/key/groove/texture when confidence gates pass, and optionally uses the source as a non-destructive chop layer. |

The reference analyser reports estimated BPM and confidence, tonal root/major-or-minor profile and confidence, offbeat/swing estimate and confidence, low/mid/high spectral-energy ratios, transient density and stereo correlation. The C11 ventu_audio_analyze_reference routine measures band energy and transient changes without modifying the source buffer. C++20 performs tempo autocorrelation and Goertzel-based chroma analysis.

The reference is a source of measurable musical characteristics, not a request to recreate a copyrighted recording. The generator creates a new deterministic arrangement from its own patterns and sound-design primitives. It does not perform neural text-to-audio generation or source separation.

## Output layout

A generated pack is written to a new name_seed_<seed> directory:

~~~text
creative-pack/
├── Music/          # full mix variations (PCM16 WAV)
├── Stems/          # separately rendered Drums / Bass / Melody WAVs
├── OneShots/       # kick, snare, hat, clap, rim, perc, bass and pluck
├── SoundFX/
│   └── CINEFORGE_.../
│       ├── *_Dry.wav
│       ├── *_Wet.wav
│       ├── *_Attack.wav
│       ├── *_Body.wav
│       ├── *_Tail.wav
│       ├── CINEFORGE_Preview.wav
│       └── cineforge_manifest.json
└── creative_pack.json
~~~

Music MIDI is exported beside each full-mix WAV when selected. The top-level manifest records domain, mode, seed, music parameters, reference measurements and the relative paths of the generated assets. Existing output folders are never overwritten.

The current stems are deterministic, separate target renders through the shared generator. They are useful for independent arrangement and mix work; they are not advertised as sample-exact additive decomposition of the full mix.

## Input, resource and execution boundaries

- Reference input: PCM16 RIFF/WAVE, mono or stereo, 8–192 kHz, within the existing 128 MiB import bound.
- Native reference analysis: maximum 4.8 million frames per analysis buffer; the effective duration depends on sample rate.
- Music export: stereo PCM16 WAV and Standard MIDI File.
- CineForge SFX export: stereo PCM24 or Float32 WAV; Creative Pack Foundry uses PCM24.
- Rendering is local and offline. There is no background capture, network inference, device-driver operation or real-time audio-host promise.
- The reference file is read-only; ordinary generation does not rewrite or delete it.
- A partially written output folder is retained after an export error for inspection. Multi-file filesystem atomicity is not claimed.

## Verification contract

The C11 DSP engine test covers band-ratio normalization, low-frequency dominance for a low-pitched fixture and rejection of non-finite input. The C++20 creative-pack test covers reference analysis, parameter adaptation, full Application-domain export, MIDI/stem/one-shot/SFX presence, manifest provenance, no-overwrite behavior and deterministic random-seed replay.

Use the portable CMake/CTest suite; the Qt UI remains optional when Qt 6 Widgets is unavailable.

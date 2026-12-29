# Procedural Instrument Forge v1

**Status:** native offline-engine integration on the implementation branch.  
**Boundary:** the C# authoring utility writes data-only recipes; it is not loaded into the audio process.

## What is connected

VentuSample now has a versioned `.vti` instrument recipe, an isolated C# 10 authoring tool and a C++20 voice renderer in the existing offline generator. The renderer layers:

- a bounded bank of inharmonic partials with per-partial damping and spectral tilt;
- three body modes for resonant character;
- an exciter transient and controlled noise/breath components;
- velocity/amplitude response, attack/decay/sustain/release shaping;
- seeded voice detune, slow pitch drift, vibrato and stereo movement;
- per-render seed isolation so procedural voice variation does not perturb the existing drum, bass or pattern random streams.

The six existing timbres remain unchanged. The procedural timbre is an explicit seventh choice and requires a valid `.vti` profile. A missing or malformed profile is rejected; the engine does not silently substitute a different instrument.

## C# authoring utility

No external NuGet packages, network access, shell invocation or managed runtime dependency is required by the renderer.

```powershell
dotnet run --project tools/InstrumentForge -- --self-test
dotnet run --project tools/InstrumentForge -- --out examples/procedural-instruments/generated --count 24 --seed 20261221
```

The generator uses a specified SplitMix64 stream rather than the platform-default `Random` algorithm. Fixed inputs create byte-identical recipe text. Output count is capped at 128; existing files are never overwritten. It provides ten material archetypes and bounded deterministic variation.

Choose **Procedural (VTI)** in the Timbre selector and browse to a generated `.vti` file. Save/load of a Ventu preset preserves the chosen recipe path.

## VTI v1 contract

The file starts with `VENTU_INSTRUMENT_V1` and contains exactly 19 printable-ASCII `key=value` fields. The native parser rejects duplicate or unknown keys, missing fields, non-printable text, overlong lines, files above 4096 bytes, unsupported families, non-finite values and out-of-range parameters. Every generated pack manifest records the instrument ID, display name, family, recipe filename and all synthesis parameters at full double precision, without leaking an absolute local path.

| Parameter | Range |
|---|---:|
| Partial count | 4–24 |
| Inharmonicity | 0–0.03 |
| Spectral tilt | 0.2–2.2 |
| Attack / decay / release | 0.2–300 / 20–8000 / 10–8000 ms |
| Sustain, body, stereo spread | 0–1 |
| Transient, noise, breath | 0–0.9 / 0–0.3 / 0–0.3 |
| Vibrato depth / rate | 0–40 cents / 0.1–12 Hz |
| Drift / voice detune | 0–18 / 0–24 cents |

## Runtime boundary and VST3 status

The recipe is data, not executable code. The C++ engine parses it on the offline render path; the synthesis loop only reads the already validated in-memory definition. The C# tool is not loaded, interpreted or called from an audio callback. No arbitrary DLL/SO loading is introduced.

This integration makes procedural instruments available to Ventu's existing offline generation engine. It does **not** create a host-loadable `.vst3` binary, a real-time callback, a VST3 host or a Steinberg-certified plug-in. The existing [VST3 platform contract](VST3_PLATFORM_V1.md) remains authoritative: a separate adapter must use an explicitly supplied Steinberg SDK and pass factory, bus, automation, state, allocation and host-integration tests before a `.vst3` deliverable is claimed.

## Verification

The native tests cover all eight bundled recipes, valid and malformed VTI files, field bounds, seeded voice determinism, seed variation, end-to-end procedural rendering and preset-path round trips. Legacy presets without the optional recipe-path field remain readable. When a .NET 10 SDK is available, CTest also runs the authoring tool's `--self-test`. Qt and .NET remain optional build dependencies.

# Ventu C# Full-Song Music Engine

**Module:** `engines/Ventu.MusicEngine`  
**Runtime:** C# 14 / .NET 10  
**Integration:** Qt workstation menu, CMake publish target and versioned JSON request  
**Execution:** local, offline, deterministic by seed  
**Status:** procedural full-song baseline implemented; pretrained neural model runtime not supplied

## What is implemented

The C# engine adds a second, isolated composition layer beside the existing C++20 sample renderer. It accepts a natural-language prompt and structured controls, creates a song plan, synthesizes multi-part audio and writes a complete local production bundle.

- **Prompt conditioning:** extracts style, mood, energy, swing, density, harmonic colour and vocal intensity into inspectable controls.
- **Song form:** plans intro, verses, pre-chorus, chorus, bridge, final chorus and outro within the requested duration.
- **Harmony:** key-aware scale selection, repeating chord progressions, chord voicings and harmonic extensions.
- **Rhythm:** style-aware kick, snare, clap, closed/open hat and crash patterns with deterministic fills and velocity variation.
- **Musical tracks:** bass, harmony/pad, lead motifs and scheduled note events.
- **Lyrics-to-vocal prototype:** syllable segmentation, scale-aware vocal note timing and a formant-based singing synthesis stem. It is a synthetic prototype, not a naturalistic neural singer or voice clone.
- **DSP:** deterministic oscillators, envelopes, transient/noise synthesis, stereo panning, short room delay, soft saturation and bounded master level.
- **Exports:** stereo master WAV, mono instrument/vocal stems, Standard MIDI File format 1 and a generation manifest. WAV export supports PCM16 or PCM24 with seeded TPDF dither.
- **Reproducibility:** request seed, engine version, arrangement details, output measurements and limitations are recorded in `generation-manifest.json`.

## Important distinction: procedural engine vs. neural model

The current working backend is `procedural-offline`. It generates complete musical arrangements and synthesizes audio in C#, but it does **not** run a trained text-to-music neural model.

No pretrained model weights, text/audio training corpus, neural vocoder or learned voice model is included. The repository therefore does not claim equivalence to Suno's learned generation quality. Code alone cannot recreate the perceptual quality of a large model trained on a licensed, curated audio corpus.

The extension contract in `Model/NeuralModelContract.cs` defines a future `INeuralMusicBackend` and a manifest validator for ONNX artifacts. Before such a backend is activated, Ventu requires a model identifier/version, SHA-256, model licence, dataset provenance, explicit memory and duration budgets, and a real runtime adapter. The interface and manifest validator are not an ONNX inference implementation. Neural inference and training remain disabled until a vetted model adapter and compatible weights are supplied.

The procedural backend is useful as an immediately runnable offline baseline, an arrangement generator and an audio-rendering target for later model output. It must not be described as neural generation or as a Suno replacement.

## Build and run

Build and test using the .NET 10 SDK:

```sh
dotnet build engines/Ventu.MusicEngine/Ventu.MusicEngine.csproj -c Release
dotnet run --project engines/Ventu.MusicEngine.Tests/Ventu.MusicEngine.Tests.csproj -c Release
dotnet run --project engines/Ventu.MusicEngine/Ventu.MusicEngine.csproj -c Release -- --request engines/Ventu.MusicEngine.Tests/fixtures/smoke-request.json
```

A request is a UTF-8 JSON file. Example:

```json
{
  "Prompt": "Cinematic modern trap with soulful minor chords, heavyweight drums and expressive lead motifs",
  "Lyrics": "Rise above the skyline, every step becomes a sign",
  "Style": "modern trap",
  "Mood": "cinematic",
  "Key": "D minor",
  "TempoBpm": 93,
  "DurationSeconds": 45,
  "SampleRate": 44100,
  "Seed": 2500,
  "GenerateVocals": true,
  "ExportStems": true,
  "ExportMidi": true,
  "ExportPcm24": true,
  "OutputDirectory": "output/my-song",
  "MasterCeilingDbfs": -1.0
}
```

## Ventu desktop integration

When the .NET 10 SDK is present, CMake publishes a self-contained executable into `build/music-engine` (RID selected from the build platform). The Qt application launches it from:

**Процесс и выполнение → Создать полноценную композицию (C# Music Engine)…**

The UI asks for a prompt, lyrics, tempo, duration, key and output folder, writes a temporary JSON request, launches the local process and displays its result. No remote API, account, subscription, upload or network access is used.

Configure with `-DVENTU_BUILD_CSHARP_MUSIC_ENGINE=ON` (default). If .NET 10 is absent, the existing C++/C11 build remains available, but the full-song menu action cannot run until the C# executable is built and bundled.

## Resource and output limits

- Duration: 8–120 seconds per render.
- Tempo: 55–190 BPM.
- Sample rates: 44.1, 48 and 96 kHz.
- Channels: stereo master, mono stems.
- WAV: PCM16 or PCM24 RIFF/WAVE.
- MIDI: format 1, 480 ticks per quarter note, separate tracks for drums, bass, harmony, lead and vocals.
- Output size and arrays are bounded by the duration/sample-rate input contract.
- The renderer runs offline and does not open audio devices or load untrusted native plugins.
- The model manifest rejects path traversal and hash mismatch. Model loading is not enabled by the current build.

## Verification scope

The dedicated no-NuGet test executable checks request validation, prompt conditioning, deterministic song planning, section coverage, note/drum/vocal event generation, deterministic PCM render, WAV/MIDI headers and complete bundle creation.

A CI smoke request additionally executes the CLI and publishes a short generated bundle as an artifact. Passing these tests proves the implemented procedural path compiles and runs; it does not establish perceptual parity with a neural music-generation service.

# Shared Game Audio Architecture v1

**Cue schema:** `reaper.game-audio-cue/v1`  
**Policy owner:** Reaper  
**Native PCM runtime:** DAK `dak_game_audio` (C17)  
**Game asset owners:** each game project  
**Creative audio production:** VentuSample

## Runtime design

Reaper owns the game-facing cue contract and semantic policy: strict cue validation, ordering, priority, bus routing and ducking profiles. It does not decode audio files, own samples, mix PCM or access an audio device.

DAK owns the bounded user-space PCM16 mixer and the stable C ABI. Games register immutable mono/stereo PCM16 clips before playback, submit bounded cue records from one producer, and let the host audio callback render interleaved stereo PCM16. The render path allocates no memory, takes no locks, performs no file/device I/O and does not decode codecs. Platform hosts own output-device lifecycle and must stop the stream before destroying the mixer.

The native mixer includes fixed voice capacity, priority-based voice stealing, four buses (music, ambience, combat and UI), linear pan, bus gain, loop/stop, saturating accumulation and atomic statistics. Supported clips must already be converted to the mixer sample rate and PCM16. WAV/FLAC/MP3 decoding and resampling belong to the game asset-loading stage, never to the render callback.

Audio remains an audiovisual side effect. It must not change combat decisions, fixed-step clocks, replay payloads or authoritative state digests. A missing clip, full queue or unavailable output device degrades to silence.

## Current game adapters

| Game / source | Host adapter | State in this change |
|---|---|---|
| Potreby | Qt 6 Multimedia output adapter over `dak_game_audio` | Voice/effect banks, profile and cue transitions integrated in the DAK branch |
| Orbital Breach | Reaper cue-policy adapter over the existing Raylib `SynthPulse` callback | Existing host synth retained; semantic flags now pass through the common cue envelope |
| Arcade1B-DX contracts | Shared C# cue DTO and bounded validator | Contract connected; no game runtime adapter is claimed because this checkout exposes the contract project, not the complete runtime |
| HopeYouRise | Reaper policy source and existing `audio.emit` game-engine command validation | Policy is available; a device backend is supplied by the consuming DAK game host |
| Ponble legacy | No complete source tree present in the accessible checkout | Adapter cannot be connected until its source is restored |

## Reaper cue shape

```text
[schema, sequence, tick_index, asset_id, entity_index, entity_generation,
 volume_permille, pan_permille, priority, bus_id, loop]
```

A global cue uses `entity_index = 4294967295` and `entity_generation = 0`. Entity-bound cues must use a valid nonzero generation. Sequence is strictly increasing, tick indices are nondecreasing, volume is 0–1000, pan is −1000–1000, and the bus id is 0–3.

Priority policy defaults:

| Cue class | Priority | Bus | Gain |
|---|---:|---|---:|
| Music | 10 | Music | 1000 |
| Ambience | 20 | Ambience | 850 |
| Attack | 70 | Combat | 820 |
| UI | 120 | UI | 850 |
| Block | 130 | Combat | 900 |
| Damage | 180 | Combat | 1000 |
| KO | 240 | Combat | 1000 |

## Potreby assets

The Potreby voice bank has 15 roster-ordered short clips derived from the uploaded `16-Bit Grunts.wav` (48 kHz stereo PCM16). Each source interval contributed its strongest 200 ms RMS region; each voice received a distinct pitch offset and 8 ms edge fades. The bank stores 48 kHz mono PCM16 samples as base64 payloads.

The effect bank has three 340 ms mono PCM16 impact variants: classic arcade, neo-digital and heavyweight cinematic. Their source WAV SHA-256 values are kept in the bank metadata. The two banks are packaged with the game instead of being loaded from an external path.

The long `Pixel Showdown (Remastered).wav` soundtrack is retained as a source asset in the user's audio library. It is not embedded in the Potreby package by this change; the mixer supports music cues, but the package still needs a streaming/decoding asset pipeline before this long-form track can ship as a runtime resource.

## Verification

The portable C17 mixer test covers validation, clip registration, stereo mix, gain, pan, priority voice stealing, looping, stop, queue overflow and stats. Run it through the root DAK CMake target:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_game_audio_tests
ctest --test-dir build --output-on-failure -R dak-game-audio-core
```

Potreby's Qt adapter additionally requires Qt 6 Multimedia. If the module is unavailable, the application remains playable and audio stays silent. The mixer itself does not depend on Qt.

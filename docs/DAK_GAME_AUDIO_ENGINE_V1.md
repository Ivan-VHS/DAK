# DAK Game Audio Runtime v1

**Contract:** `dak.game-audio-runtime/v1`  
**Owner:** DAK user-space game runtime  
**Language:** C17  
**Status:** host-testable real-time mixer core; physical device provider and codec/asset loader are separate qualification gates.

## Runtime boundary

HopeYouRise uses this runtime through the DAK user-space host. Reaper remains the owner of gameplay audio policy and versioned `.rpr` command validation. DAK owns the native mixer, voice lifecycle, PCM processing and stream callback entry point. Pytyliki or a future trusted host provider owns device discovery, stream negotiation, hardware clocking and privileged transport. No audio callback or game mixer is placed in the DAK kernel.

```text
HopeYouRise simulation / combat events
        |
        v
Reaper audio_policy.rpr
  scene and command validation
        | audio.stream.submit (capability-checked host request)
        v
DAK dak_game_audio (C17 user-space)
  music + SFX + voice + ambience + UI buses
  fixed voice pool + bounded SPSC command queue
  sample-rate conversion + per-bus DSP + platform profile
        | render_f32() from a qualified audio callback
        v
trusted DAK host / Pytyliki device provider
        |
        v
PCM device stream
```

## Implemented capabilities

- 64-voice maximum with deterministic priority-based voice stealing; caller chooses a smaller bound at initialization.
- Five independently controlled buses: music, SFX, voice, ambience and UI.
- Immutable mono/stereo floating-point PCM clip views, linear resampling, pitch control, equal-power mono pan, stereo balance, one-shot and loop playback.
- Bounded single-producer/single-consumer command ring; callback does not allocate, acquire locks, access files, perform decoding, create threads or call device APIs. Atomic queue support is verified as lock-free at initialization.
- Per-bus gain smoothing, low/high-pass filtering, saturation, envelope compression, feedback delay and four-line feedback reverb. Delay/reverb memory is caller-allocated and cleared before use.
- Mono, stereo, 5.1 and 7.1 host output layouts, with deterministic profile bandwidth and output quantization/dither.
- Eight platform emulation profiles: 8-bit arcade/22.05 kHz mono; 16-bit handheld/32 kHz stereo; disc-era 32 kHz; CD-era 44.1 kHz; early-3D 48 kHz; modern 48 kHz 5.1; modern PC 96 kHz; native 96 kHz float.
- Input validation covers ABI, profile/device mismatch, clip bounds, finite controls, effect-memory size, wet-mix headroom, command queue capacity and callback frame budget.

The profile is a rendering/compatibility target. It does not replace the physical device's negotiated sample format. The callback accepts and returns interleaved float PCM; the trusted provider performs the final hardware-format conversion.

## Audio asset lifetime

The decoder/resource service loads or streams assets outside the callback and exposes immutable decoded float PCM views. The clip descriptor and source sample storage must remain alive while a queued PLAY can reference them and until the host has established that the voice has stopped and no further callback can read it. The engine intentionally does not parse WAV/FLAC/OGG/MP3, read files or allocate an asset cache on the real-time thread.

Music is played through the looping clip path; seamless loops should be pre-trimmed and authored with matching boundary samples or short crossfade baked into the asset. Sound effects and character voices use short one-shot clips and may be assigned priorities to protect critical feedback.

## Threading and host obligations

- Exactly one producer thread may enqueue commands, and exactly one audio callback thread may render. A second producer requires an external serialized command stage.
- The host must stop the callback before shutdown, reconfiguration, or freeing any caller-owned clip/effect memory.
- No API call may race with engine shutdown. Engine/clip memory is not internally reference-counted.
- Use bounded callback sizes no larger than the configured `max_block_frames` (1–2048). A larger block is rejected without writing output.
- Device loss, underrun recovery, audio clock drift, hot-plug, thread priority and backend-specific latency are responsibilities of the trusted provider, not the pure mixer.

## Build and verify

```sh
cmake -S . -B build -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_audio_tests --parallel
ctest --test-dir build --output-on-failure -R dak-game-audio-runtime
```

The acceptance suite covers profile mapping, invalid device formats, music/SFX mixing, looping, block limits, bounded command overflow, DSP memory and wet-mix validation, non-finite controls, and sanitizer execution. A production hardware release still requires a qualified device provider on each target OS/device family, latency/underrun measurements under load, and asset-decoder package qualification.

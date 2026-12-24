# HopeYouRise audio runtime in DAK / Potreby

The dak_potreby_hyr_engine target now vendors the same HYR real-time mixer as the upstream Reaper revision recorded in PROVENANCE.md. The public hyr/audio.h header is installed with the existing HYR headers, so the app can create the engine and feed it decoded PCM.

## Game audio path

- Game/update code sends play, stop, bus-gain and profile commands through the HYR bounded SPSC queue.
- One user-space host audio callback calls hyr_audio_render() and receives interleaved F32 stereo blocks.
- The DAK host/device provider owns audio output and conversion from F32 stereo to the selected PCM device format.
- The DAK kernel remains a PCM device boundary only. It does not run game mixing, codecs or DSP.
- VentuSample remains responsible for offline editing, mastering, loudness and source-pack preparation. HYR is the runtime playback/DSP stage.

The engine exposes 32 voices and four buses (music, SFX, voice, UI). Per-voice controls include pitch, pan, gain, low-pass cutoff, saturation and quantization. Master profiles approximate high-resolution, arcade, console-style and handheld output characteristics. They are sound-design profiles, not cycle-accurate hardware emulators.

## Build and tests

Build target: dak_potreby_hyr_engine dak_potreby_hyr_audio_tests  
CTest filter: dak-potreby-hyr-audio

Package and install metadata now include data/hope-you-rise-audio.v1.json.

## Current asset and platform limits

The repository's music library manifest documents the six-track upload pack and legacy playlist roles, but its asset_import_status says the original audio binary copy is pending. Therefore this change does not fabricate MP3 files or silently enable music autoplay. The mixer accepts decoded F32 PCM once the original assets are imported. Device loopback, xrun/underrun telemetry, callback worst-case timing and latency qualification still require a concrete DAK PCM host provider and target hardware.

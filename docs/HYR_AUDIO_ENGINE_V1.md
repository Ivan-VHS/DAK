# DAK / HopeYouRise audio runtime v1

The complete Reaper source is pinned in DAK under ecosystem/Reaper and federation/Reaper. Its public audio headers are consumable from C17 and C++17 when compiled with the same toolchain. HYR's canonical C17 audio mixer is owned by that Reaper revision. DAK builds a separate user-space host bridge; no game-audio DSP is placed in the kernel.

## Ownership

- HYR: fixed-capacity game music/SFX mixer, sample-rate conversion, voices, buses and realtime DSP.
- Reaper: gameplay audio policy, validation of game voice and platform profile requests.
- DAK user space: device enumeration, negotiated stream format, callback lifecycle, PCM transport, output routing, device loss and underrun/overrun recovery.
- DAK kernel: process/device isolation and ordinary scheduler services only.

## Build and test

The root CMake build includes integrations/hope_you_rise when the Reaper submodule provides the hyr target. The target dak_hyr_audio_host bridges the HYR float32 renderer to float32 or signed 16-bit mono/stereo device buffers. Its test suite validates state transitions, generation changes, conversion clipping and size checks.

A native WASAPI, ALSA/PipeWire, CoreAudio or other platform provider is still required to actually open the physical device, clock callbacks, handle hot-unplug and recover from underruns. Hardware qualification must measure callback p50/p95/p99/max duration and output latency under load.

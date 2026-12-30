# Ventu DAW engine and desktop v1

**Status:** portable DAW graph and first device-connected desktop workflow are implemented on branch feat/ventu-daw-foundation. This is a bounded v1 feature set, not a claim of full parity with established DAWs.

## Implemented native contracts

- Project tempo, meter and bounded track identities.
- Audio clips with non-destructive take lists, active-take selection and bounded region comping. Clip-relative `[IN, OUT)` regions select different takes without changing source recordings.
- Frame-based arrangement, transport, and bounded stereo-float rendering.
- Channel gain, pan, mute, solo, master trim, bus outputs and pre/post-fader sends.
- Ordered stereo insert-processor chains on audio tracks and the master bus. Processor preparation is off-thread; processing receives preallocated planar float blocks in the render path. Declared track/master latency and tail are reported.
- Gain and pan automation with frame-based interpolation.
- Audio-track record arming and bounded preallocated stereo input capture, finalized as a reusable take.
- Project validation for IDs, source ranges, sample rates, automation, routing targets, feedback cycles and numeric limits.
- Per-track peak/RMS and master peak/RMS snapshots.
- Offline project bounce through the same mixer graph, followed by Ventu's existing linked-channel true-peak mastering processor and PCM16 WAV export.

The standalone ventusample_daw target has no Qt dependency. Generator behavior, presets and PCM pack formats remain separate.

## Desktop DAW tab

The Qt desktop DAW tab currently exposes:
- Audio output and input device selection through QMediaDevices.
- Audio/bus track creation, bounded PCM16 WAV import, clip/take hierarchy, active-take selection and clip-relative take comping. Select a take row, enter `[IN, OUT)` frame bounds and apply the comp range while transport is stopped.
- Transport playback through QAudioSink.
- Recording from QAudioSource to a record-armed audio track. A recording can become a new clip or an alternate take.
- Track gain/pan/mute/solo/record-arm controls, bus output assignment, master gain and peak/RMS metering.
- Offline master print to PCM16 WAV with linked true-peak limiting.
- Optional VST3 effect insertion and generic normalized parameter controls when the official Steinberg SDK host is enabled.

The device adapter negotiates mono/stereo Float32 or Int16 at the project's sample rate and uses fixed preallocated blocks. Its QIODevice data methods perform no file I/O or UI work. Qt Multimedia documents the QAudioSink and QAudioSource device-to-QIODevice stream model; this is a bounded soft-real-time design, not a hard-real-time guarantee for Qt, operating-system audio backends or third-party plug-ins.

## Build

The desktop DAW tab requires Qt 6 Widgets and Qt 6 Multimedia:

~~~sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

VST3 is an explicit optional build requiring a local Steinberg SDK:

~~~sh
cmake -S . -B build-vst3 -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_VST3_HOST=ON -DVENTU_VST3_SDK_ROOT=/path/to/VST3_SDK
~~~

The SDK is never downloaded implicitly.

## Current v1 limits

- Session save/load, media relinking, autosave, undo/redo and crash recovery.
- Waveform drawing/editing, drag/drop clip moves, trim/fade tools, grid/snap, loop ranges and sample-accurate edit handles. Comp regions currently use explicit clip-relative frame bounds; timeline ruler/drag editing remains future work.
- High-quality automatic sample-rate conversion; DAW imports must match the active session rate. The current source loader accepts bounded PCM16 WAV.
- MIDI playback, MIDI recording, piano roll, virtual instruments and external MIDI devices.
- Mixer send editor, automation lane editor, sidechain UI, multi-bus VST3 routing and automatic plug-in delay compensation.
- Native plug-in editor embedding and plug-in component/controller state save/restore.
- Real-time loudness analysis and a configurable mastering dialog/preset system.

Recording is explicit and foreground-only. The engine preallocates a bounded stereo buffer before capture; v1 limits one capture to 20 million frames. No ambient or background audio capture is performed.

# Ventu VST3 Platform Contract v1

**Implementation status — 2026-12-08:** the optional native VST3 audio-effect host adapter is present in src/vst3/vst3_host.cpp on branch feat/ventu-daw-foundation and is connected to the DAW insert graph. The DAW UI can scan installed VST3 modules, present audio-effect classes, load a user-selected module on an audio track and edit generic normalized parameters.

Build only when the official Steinberg SDK is already available locally:

~~~sh
-DVENTU_BUILD_VST3_HOST=ON -DVENTU_VST3_SDK_ROOT=/path/to/VST3_SDK
~~~

Plug-ins execute native code inside the Ventu process. Loading is an explicit user action; only load modules from trusted publishers and locations.

## Implemented v1 boundary

- Official Steinberg VST3 SDK hosting/module loading.
- Audio-effect class discovery and explicit load.
- One main mono/stereo audio input bus and one main mono/stereo output bus.
- Float32 block processing.
- Parameter metadata and normalized parameter update events transferred to processing.
- Latency/tail reporting exposed to the shared DAW insert graph.

## Not implemented yet

- VST3 instruments, MIDI event processing, event buses or piano-roll integration.
- Multi-bus and sidechain layouts.
- Native vendor editor embedding and host window management.
- Persistent plug-in component/controller state, project recall and preset management.
- Automatic plug-in delay compensation and latency-aligned parallel routing.
- Compatibility qualification for every third-party plug-in or host certification.

The generic DAW parameter panel is not a replacement for the plug-in's own editor. The host stays optional so portable engine builds do not require the Steinberg SDK.

## Product target

Ventu Studio is a standalone DAW backed by a shared portable audio graph. Native VST3 effects are an optional adapter at the desktop boundary; DSP and graph ownership remain in Ventu's engine. No VST3 SDK or binary dependency is fetched automatically.

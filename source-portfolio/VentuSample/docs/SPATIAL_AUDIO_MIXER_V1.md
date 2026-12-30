# Ventu Spatial Audio — .vas and Position Mixer v1

This feature is split into two deliberately separate contracts.

## Ventu Audio Script (.vas)

`examples/audio-scripts/spatial-field.vas` is a valid Ventu Audio Script v1 program. It compiles through the existing bounded parser into a declarative offline DSP chain:
- `relativity-pan` shapes stereo field and interaural timing using existing plugin parameters.
- `doppler-horizon` adds an offline source-motion coloration effect.
- `coherence-meter` provides a non-mutating signal measurement step.

The .vas language currently carries plugin IDs and the four scalar parameters `amount`, `tone`, `rate`, and `mix`. It does **not** express arbitrary scene transforms, listener poses, asset loading, or per-voice 3D coordinates. The example does not claim real-world Doppler simulation or live spatial rendering.

## Position-based spatial mixer

The new C++20 `mixSpatialAudio` API accepts explicit mono PCM spans, source positions, listener position/right-axis, distance parameters and a caller-owned interleaved stereo output. It performs bounded equal-power panning and inverse-distance attenuation offline. It is a separate low-level call because the existing .vas chain format has no typed voice/scene binding syntax.

## Combined offline workflow

1. Compile and execute a .vas chain on each source buffer using `compileAudioScript` and `executeAudioScript`.
2. Bind the resulting mono buffers to `SpatialAudioVoice` values in application-owned memory.
3. Call `mixSpatialAudio` with the listener pose and stereo output.
4. Inspect `SpatialAudioMixReport` for processed frames, mixed voices, peak and RMS.

No device is opened and no realtime callback or OS audio provider is created.

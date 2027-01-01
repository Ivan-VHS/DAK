# DAK / HopeYouRise PCM output host v2

This C17 boundary streams immutable PCM assets prepared by VentuSample to a DAK-owned platform audio callback. It is an output adapter, not an audio engine: it does not synthesize, mix, resample, apply effects, decode files, open a physical device, or allocate memory in the callback.

The provider negotiates the device and calls `dak_hyr_audio_host_render` with the negotiated stream generation. A caller-owned PCM source may be float32 or signed 16-bit mono/stereo. Source sample rate and channel count must match the negotiated stream; this keeps resampling and production in VentuSample instead of silently introducing another DSP path.

The adapter provides:
- bounded callback and output-buffer validation;
- open/running/paused/faulted/closed lifecycle;
- stale-generation rejection and silence on paused, stale, empty, or finished output;
- optional looping of immutable source data;
- float32 / signed-16 format conversion only;
- lock-free atomic counters and no callback allocation or blocking locks.

The source buffer is borrowed and immutable. The platform provider must stop and join callbacks before changing the source or releasing its memory. Source changes are allowed only while the stream is open or paused. Device enumeration, endpoint negotiation, callback scheduling, device loss and recovery remain DAK platform-provider responsibilities.

Target: `dak_hyr_audio_host`. Tests: `dak-hyr-audio-host`.

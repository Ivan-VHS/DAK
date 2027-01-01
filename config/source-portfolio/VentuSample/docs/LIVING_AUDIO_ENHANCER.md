# Living Audio Enhancer

## Purpose

The Living Audio Enhancer is a VentuSample-owned C++20 DSP stage for adding controlled harmonic density and perceptual shape to procedural samples. It is integrated into the common pack-export path after deterministic stochastic routing and before the existing mastering stage.

The feature is opt-in (livingEnhancementEnabled defaults to false) so existing presets and render identities remain stable unless the producer explicitly enables it.

## Signal path

1. **Asymmetric saturation with oversampling.** 2x or 4x high-rate interpolation, asymmetric transfer curve and a windowed-sinc low-pass decimator reduce foldback from the nonlinear stage.
2. **DC control.** A 20 Hz one-pole blocker removes bias introduced by asymmetric shaping.
3. **Transient shaping.** Fast and slow envelope followers separate attacks from sustained energy and apply bounded punch.
4. **Harshness control.** A focused upper-mid band detector reduces resonant buildup only when its envelope crosses a threshold.
5. **Stereo image.** Mid/Side width is applied after filtering Side content below 150 Hz, retaining a centered low end.
6. **Analog character.** Seeded, low-level noise and slow bias drift are deterministic for a given render seed.
7. **Bounded lookahead.** A linked-channel sample-peak stage uses preallocated ring/deque storage. The existing masterAudio remains the final true-peak mastering authority.

## API and execution contract

- LivingAudioEnhancer::prepare() allocates its FIR history, delay ring and peak queue before processing.
- processBlock() accepts interleaved mono/stereo float frames, supports exact in-place processing, and performs no dynamic allocation, filesystem access, locks or logging. A processor instance belongs to one independent stream.
- Call reset(seed) at a stream boundary. The seed controls the pseudo-random noise and drift sequence.
- Configuration and sample input are validated before state or output is mutated. Invalid blocks are rejected.
- enhanceAudio() is a transactional offline adapter. It pads and trims the processor latency, preserves the original frame count, and commits the processed samples only on success.
- The generator derives a dedicated AudioEnhancement seed stream for each variation. The algorithm identifier and control values are included in the pack manifest when enabled.
- Preset v1 stores the enhancer switch and controls as optional fields. Older v1 presets remain valid and receive the disabled default.

## Limits

This is a native offline-render / bounded block-processing DSP component. It does not add a VST, AU, live audio-device host, driver, or DAW callback integration. The streaming block API is not evidence of a deployed hardware audio backend.

## Controls

Warmth, transient punch, stereo width and de-harsh amount are normalized 0–100% controls. The pack renderer currently uses 4x oversampling, 2 ms lookahead and 80 ms release, followed by the existing oversampled true-peak mastering stage.

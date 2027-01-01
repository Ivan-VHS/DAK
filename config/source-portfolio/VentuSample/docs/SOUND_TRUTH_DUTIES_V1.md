# Sound Truth Duties v1

**Status:** implemented C11 offline-audio contract  
**DSP owner:** VentuSample (ventusample_pytyliki_dsp)  
**Control contract:** Reaper integrations/reaper/sound_truth_duties.rpr  
**C API:** src/compat/pytyliki-dsp/sound_truth.h

Sound Truth turns the twenty named duties into explicit buffer operations and processing guarantees. The DSP implementation is C11 in the Pytyliki-derived module already owned by VentuSample. Reaper validates the versioned control catalog; it does not parse audio buffers, execute arbitrary Iron AST records, or run audio work in a callback.

## Duty catalog

| # | Duty | Implemented responsibility | C11 API |
|---:|---|---|---|
| 1 | Sound Direct Purpose | Explicit purpose tag: sample, loop, drum, bass, vocal or ambience | pl_sound_purpose_name, pl_sound_purpose_valid |
| 2 | Sonic Linear Role | Bounded, preflighted linear gain in dB | pl_sound_apply_linear_gain |
| 3 | Acoustic Upright Task | One-pole DC/high-pass removal with an explicit cutoff | pl_sound_remove_dc |
| 4 | Auditory Honest Duty | Peak, RMS, DC, crest and clipped-sample measurement | pl_sound_measure_honest |
| 5 | Aural Frank Responsibility | Reject malformed buffers, unsupported metadata and non-finite samples | pl_sound_validate_buffer |
| 6 | Audio Signal Truthful Operation | Explicit sample-peak ceiling in dBFS | pl_sound_apply_peak_ceiling |
| 7 | Soundwave Sincere Activity | Offline windowed-sinc sample-rate conversion with anti-alias cutoff | pl_sound_resample_sinc |
| 8 | Soundtrack Genuine Process | Transactional fixed-order offline render profile | pl_sound_process_offline |
| 9 | Recording Authentic Objective | Explicit bounded PCM16 WAV read/write | pl_sound_load_pcm16_wav, pl_sound_write_pcm16_wav |
| 10 | Playback Uncurved Goal | Transparent bypass copy; samples are copied without gain or filtering | pl_sound_bypass_copy |
| 11 | Stereophonic Level Assignment | Independent left/right gain assignment for stereo buffers | pl_sound_apply_stereo_levels |
| 12 | Phonic Aligned Utility | Integer-sample left/right alignment with zero-filled boundaries | pl_sound_align_stereo |
| 13 | Acoustics Even Use | Equal-power dry/wet crossfade with exact 0% and 100% endpoints | pl_sound_mix_equal_power |
| 14 | Soundscape Ordered Capability | Caller-specified, validated offline processing order | pl_sound_process_ordered_chain |
| 15 | Resonance Conventional Performance | RBJ biquad low-pass with bounded resonance/Q | pl_sound_apply_resonant_lowpass |
| 16 | Tone Traditional Procedure | Bounded sine reference-tone generation | pl_sound_generate_tone |
| 17 | Vocal Uncomplicated Operation Mode | Simple vocal cleanup: high-pass plus peak compression | pl_sound_apply_vocal_basic |
| 18 | Audition Plain Mechanism | Deterministic A/B buffer selection without device playback | pl_sound_audition_ab |
| 19 | Waveform Unambiguous Application | Explicit linear fade-in/fade-out envelope | pl_sound_apply_fade |
| 20 | Audio Output Unwavering Activity Scope | Final sample-peak ceiling and output measurement | pl_sound_finalize_output |

The machine-readable Reaper catalog carries these exact names, stable ordinals, API names, duty classes and the required offline_worker context. Its sound_profile_valid function validates the 19-field control profile, including target-rate filter limits and the frame count after resampling. sound_build_offline_plan returns a versioned ventusample.sound-truth-plan.v1 record with the effective output rate, output frame count and ordered DSP stage names. The native host maps that validated plan to pl_sound_profile and pl_sound_step; this is an explicit integration boundary, not an implicit general-purpose Reaper-to-DSP FFI. The C test checks the corresponding C11 duty catalog and API mapping.

## Buffer and format contract

The C11 operations accept only interleaved float32 mono/stereo buffers with:

- sample rate: 8,000–192,000 Hz;
- frame count: 1–4,800,000;
- finite sample values;
- valid channel count (one or two).

PCM16 WAV is the explicit file interchange format for the read/write wrappers. File access is performed only when the caller explicitly invokes the WAV API with a path. The processing functions do not discover files, open devices, launch processes or access the network.

The common profile uses bounded values: gain −60…+24 dB; DC cutoff 1…60 Hz when enabled; per-channel gain −24…+24 dB; stereo alignment −256…+256 samples; resonant low-pass Q 0.5…20; vocal threshold −36…−3 dB and ratio 1:1…6:1; wet mix 0…100%; final sample ceiling −24…0 dBFS. A zero target sample rate or zero filter cutoff disables that optional stage. Fade lengths are validated against the rounded output frame count when resampling is requested, not merely the input frame count.

## Ordered and transactional rendering

pl_sound_process_offline applies the standard sequence:

1. optional sinc resampling;
2. linear gain;
3. optional DC removal;
4. stereo channel level assignment;
5. optional integer-sample stereo alignment;
6. optional resonant low-pass;
7. vocal cleanup only when purpose is vocal;
8. optional fade envelope;
9. equal-power dry/wet mix;
10. final sample-peak ceiling and measurement.

pl_sound_process_ordered_chain exposes the same bounded stages for callers that need a different order. Each step can occur once. If resampling is requested, it must be first. The output ceiling is mandatory and must be last.

Both pipeline functions copy the source and dry reference into bounded working buffers. They commit the finished buffer only after every requested stage and final measurement succeeds. Invalid plans, failed allocation, malformed data or a processing error leave the caller's original buffer unchanged.

## Deliberate limitations

- Rendering is offline only. There is no audio callback, device playback, live recording, VST/AU hosting or hardware control.
- Stereo alignment is integer-sample alignment, not fractional-delay or phase-response estimation.
- The vocal mode is a simple high-pass and peak compressor. It is not a de-esser, speech detector, LUFS targeter or mastering chain.
- The finalizer enforces a sample-peak ceiling, not a true-peak or loudness certification.
- A/B audition selects one supplied buffer. It does not start playback.
- Tone generation is a sine reference tone, not a complete oscillator/synthesizer.
- No operation interprets arbitrary Reaper source, arbitrary Iron syntax, plugin code or an untrusted processing graph.

## Verification

The compiled C11 regression target is ventusample_sound_truth_tests, registered with CTest as ventusample-sound-truth-duties-v1.

The Reaper control-contract fixture is integrations/reaper/sound_truth_duties.rpr. The Reaper integration workflow runs it with python -m reaper --check and requires the exact output marker VENTUSAMPLE_SOUND_TRUTH_DUTIES:PASS.

Build and run the native tests with:

~~~sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R sound-truth
~~~

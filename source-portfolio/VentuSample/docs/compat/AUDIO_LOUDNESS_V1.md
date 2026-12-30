# EBU R128 loudness analysis v1

**Status:** implemented C11 slice; 48 kHz mono/stereo only  
**API:** `pytyliki_audio_loudness_analyze_v1`  
**JSON contract:** `pytyliki.audio-loudness.v1`

## Measurement model

The analyzer applies the two BS.1770-5 K-weighting biquads using the normative 48 kHz coefficients. It then reports:

- **Momentary (M):** the final sliding 400 ms window, ungated.
- **Short-term (S):** the final sliding 3 s window, ungated.
- **Integrated (I):** 400 ms blocks at a 100 ms hop (75% overlap), first with the absolute -70 LUFS gate and then with the relative gate 10 LU below the absolute-gated programme loudness.

The integrated calculation discards incomplete terminal blocks. Mono and stereo use unity channel weighting. This first version deliberately does not claim 5.1/multichannel channel layouts.

## C11 contract

Header: `src/compat/pytyliki-dsp/audio_dsp.h`  
Implementation: `src/compat/pytyliki-dsp/audio_loudness.c`  
Tests: `tests/compat/test_audio_loudness.c`  
Library: `ventusample_pytyliki_dsp`

The input is a caller-owned, interleaved mono/stereo float view. The accepted sample rate is exactly 48,000 Hz because v1 uses the published 48 kHz filter coefficients without resampling or coefficient redesign. The frame limit is 20,000,000. The call is synchronous, read-only, performs no heap allocation and retains no pointers. Its integrated rolling window uses a four-slot 100 ms energy ring; the trailing 400 ms and 3 s windows are accumulated directly. Working storage is fixed and does not scale with the frame count.

`struct_size` and `abi_version` are included in the result. A window validity flag is false when the source is too short or the measurement window is digital silence; invalid values are zero rather than NaN or infinity. The result is published only after both gating passes finish successfully.

## Versioned JSON report

`pytyliki_audio_loudness_json_v1` writes the report into a caller-owned buffer. The caller supplies the buffer capacity; the function does not allocate. The capacity includes the NUL terminator, while `written` reports the JSON byte count without it. A short buffer or invalid report leaves both output and `written` unchanged.

Loudness values are serialized as integer milli-LUFS. This keeps JSON numeric formatting deterministic and independent of the process locale. The shared Draft 2020-12 schema is mirrored as `schemas/pytyliki.audio-loudness.v1.schema.json` in Reaper and Pytyliki. The measurement record itself does not claim a source digest; source identity and file provenance belong in an outer evidence envelope.

## Verification

The CTest target `ebu-r128-loudness-v1-tests` covers:

- the 1 kHz stereo -18 dBFS calibration signal;
- mono/stereo weighting;
- the 400 ms, 3 s and integrated windows;
- absolute and relative gating;
- silence and incomplete windows;
- NaN rejection and output-preservation behavior;
- deterministic JSON and short-buffer atomicity.

## Explicit limits

This API is an offline measurement primitive, not a real-time meter or mastering chain. It does not decode WAV/PCM files, apply gain, measure true peak, calculate loudness range (LRA), process surround layouts, resample other sample rates, or run DSP effects. True-peak safety must not be inferred from LUFS alone.

## References

- [ITU-R BS.1770-5 — Algorithms to measure audio programme loudness and true-peak audio level](https://www.itu.int/rec/R-REC-BS.1770/en)
- [EBU Tech 3341 — EBU Mode metering to supplement loudness normalisation](https://tech.ebu.ch/docs/tech/tech3341.pdf)
- [EBU loudness technical overview and test signals](https://tech.ebu.ch/loudness)

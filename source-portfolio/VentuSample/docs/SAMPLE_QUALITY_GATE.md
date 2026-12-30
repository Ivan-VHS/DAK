# Sample Quality Gate

**Status:** implemented as a C++20 offline analysis module; platform build and CI evidence pending.  
**Owner:** VentuSample audio/DSP domain  
**Entry point:** `ventu::analyzeSampleQuality` in `src/sample_quality.hpp`

## Purpose

The Sample Quality Gate provides a repeatable technical inspection of a sample, loop, stem or rendered WAV. It combines existing Ventu analyzers instead of creating competing peak and loudness implementations. Analysis is local and read-only: the source `AudioBuffer` is never changed.

This is a technical signal-integrity gate, not an automatic judgment of musical taste, arrangement, originality, emotional impact or prompt adherence. It does not claim feature parity with Suno or any other generative music platform. That would require a separately defined perceptual benchmark, diverse reference corpus, listening tests and model-generation capabilities.

## Measurements

The report includes:

- Input validity, sample rate, channel count, frame count and duration.
- Sample peak, an interpolated inter-sample peak estimate, RMS and crest factor.
- Per-channel DC-offset maximum and clipped-sample ratio.
- Opening 50 ms RMS relative to whole-file RMS as a transient/body indicator.
- Stereo correlation and a mono fold-down RMS ratio to expose cancellation risks.
- Integrated loudness when the signal is long enough and supported by the existing BS.1770-5 analyzer.
- A bounded 4096-point maximum radix-2 FFT profile: spectral centroid, flatness and normalized energy in sub, low, mid, upper-mid and air bands.

The spectrum is descriptive, not a genre-neutral target curve. A low centroid may be correct for a sub or bass sample. Absence of integrated LUFS for a sub-400 ms one-shot is reported as informational, never as a fabricated number or an automatic failure.

## Score and diagnostics

The report exposes a 0–100 **technical score**, stable issue codes, severity, dimension, explanation and remediation guidance.

Grade mapping:

| Grade | Score |
|---|---:|
| Excellent | 92–100 |
| Strong | 82–91 |
| Usable | 70–81 |
| Needs work | 50–69 |
| Rejected | 0–49 |

The default gate requires a score of at least 75 and no Error-level issue. The profile makes thresholds explicit and overridable per material or delivery specification. Default checks cover digital silence, very low RMS, clipping, estimated true-peak headroom, DC offset, stereo phase cancellation, duration and an optional target-LUFS deviation.

The score is a deterministic engineering heuristic, not a trained perceptual-quality model. It must not be marketed as an objective measure of artistic quality. Thresholds should be calibrated against named fixtures and use-cases before being used as a release policy.

## Bounded repeatability rounds

`SampleQualityOptions.maxRounds` accepts a caller-supplied budget ceiling from **654** through **6,548,531,251**. It is not a request to burn that many identical complete scans. The analyzer compares repeated reports and exits as soon as the configured number of consecutive full reports agrees (default: three). At most eight full analysis passes are executed in one call; a safety-cap warning is emitted if the evidence does not converge. This prevents an enormous user-supplied ceiling from becoming a CPU-denial-of-service vector.

The repeated passes validate deterministic report convergence; they do not iteratively repair the audio. The current gate is read-only and returns recommendations. Any future repair workflow must operate on a separate working copy, show the proposed transformation, preserve the original and re-run the gate against before/after evidence.

## Desktop workflow

Open **Диагностика и анализ → Проверить качество WAV…**. Ventu imports a bounded PCM16, PCM24 or IEEE Float32 WAV through the existing audio-suite reader, runs the local gate, logs a compact result and shows issue-specific recommendations. The current desktop report is a WAV inspection flow, not a live-input meter or background watcher.

## Current limits

- No neural audio embedding, semantic similarity, genre recognition or musicality score.
- No claim of Suno-level generation or mastering; this gate only measures properties implemented in the local signal path.
- No automatic destructive repair, loudness normalization, denoising, de-clicking or de-reverberation.
- Estimated true peak is based on Ventu's existing inter-sample peak estimator; it is not represented as an external certification.
- Spectrum analysis uses a bounded mid-file window and is a diagnostic snapshot, not a full time-frequency or perceptual masking analysis.
- Build, test and UI validation must be tied to a specific revision and platform. An unrun check remains unverified.

## Verification

The dedicated C++ test executable is `ventusample_sample_quality_tests`; CTest name: `ventusample-sample-quality-gate`. Test coverage includes repeatability and read-only behavior, short one-shots, silence, clipping, anti-phase stereo, malformed frames, non-finite samples, round-budget limits and a profile-specific loudness target.

Run the native test suite with:

```sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

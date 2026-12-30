# Automatic Sound Completion v1

Sound Completion analyzes a selected offline mono/stereo buffer, proposes a deterministic DSP chain from a curated subset of the built-in Quantum Audio catalogue, applies it transactionally, runs the existing true-peak mastering stage when needed, and exports a new WAV from the desktop dialog.

This is a measured repair assistant, not a guarantee of objectively “perfect sound”. Thresholds are transparent starting points; listening, reference comparison and translation checks remain necessary.

## Desktop workflow

Open **Плагины → Sound Completion — автоподбор звука…**. Load a WAV, choose a target, inspect the analysis and proposed chain, then explicitly apply and export to a separate file. The source file is not overwritten.

## Profiles

| Target | Direction |
|---|---|
| Heavyweight Hip-Hop | Firm low-frequency center, punch and controlled crest |
| Balanced | Restrained general-purpose corrections |
| Warm | Subtle harmonic colour |
| Wide | Upper stereo detail, guarded by phase-correlation checks |

An integrated-LUFS target can be set by core API callers; no universal loudness target is assumed by default.

## Analysis evidence

Peak, RMS, crest factor, DC offset, clipped sample count, stereo correlation, low/mid/high band RMS, low-to-mid and high-to-mid ratios, stereo side-to-mid ratios, oversampled true peak and (when measurable) BS.1770-5 integrated loudness.

## Curated catalogue

| Module | Role |
|---|---|
| **quark-confiner** | Center excessive low-frequency side energy |
| **tunneling-filter** | Correct excessive low-to-mid energy |
| **charm-exciter** | Restore restrained upper-harmonic detail |
| **gluon-glue** | Control excessive crest / peaks |
| **pion-punch** | Add restrained transient contour for the punch profile |
| **string-tension** | Expand upper stereo detail for the Wide profile |
| **strange-quark** | Add low-mix warmth |
| **true-peak-master** | Run the existing offline mastering/true-peak finalizer |

The first seven entries are existing Quantum Audio DSP processors. The finalizer is an orchestration label for the existing mastering engine, not a dynamic plugin.

## Core API

```cpp
#include "sound_completion.hpp"

auto profile = ventu::makeSoundCompletionProfile(
    ventu::SoundTarget::HeavyweightHipHop);

const auto plan = ventu::buildSoundCompletionPlan(audio, profile);
if (!plan.valid) {
    // Present plan.error to the user.
    return;
}

const auto result = ventu::applySoundCompletion(plan, audio);
// The plan is revalidated against the current samples before processing.
```

Use `autoCompleteSound(audio, profile)` for an explicit one-call in-app operation.

## Safety and limits

- Existing built-in modules only; no arbitrary DLL/SO, script, shell, download, network inference, live device or real-time host.
- Analysis is read-only; processing runs on a private copy and commits only after every DSP, mastering and post-analysis stage succeeds.
- A plan is bound to its source samples by a deterministic 64-bit FNV-1a fingerprint. This is a stale-buffer guard, not a cryptographic signature.
- The proposal is regenerated before execution; changed plugin IDs, order, parameters or mastering options are rejected.
- Mono material is never widened. Strongly anti-correlated stereo material triggers a warning and disables automatic widening.
- Source clipping cannot be reconstructed; a limiter only contains output peaks.
- Bounded to 20,000,000 frames, mono/stereo and 8–192 kHz. Mono input is exported as dual-mono stereo PCM16 because the existing shared WAV writer accepts stereo buffers only.

## Limitations

This release contains the core engine and Qt WAV workflow. It does not implement reference-track matching, stem-aware processing, source separation, trained perceptual assessment or a genre loudness database. Measured thresholds cannot replace critical listening.

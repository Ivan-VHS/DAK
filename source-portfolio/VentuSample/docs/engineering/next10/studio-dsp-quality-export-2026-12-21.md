# NEXT-10 — Studio DSP quality and extended WAV export

Date: 2026-12-21  
Repository: Ivan-VHS/VentuSample  
Branch: feat/studio-dsp-quality-export-2026-12-21

## Known / Inferred / Unknown

- Known: VentuSample owns offline DSP and deterministic rendering; its native product stack is C++20/C11.
- Known: the current mastering stage already provides optional DC removal, high-pass filtering, a linked lookahead limiter and an interpolated true-peak estimate.
- Known: the primary C++20 WAV path previously supported PCM16 only; PCM16 is used by existing callers and pack output.
- Known: the imported C# material is a technical reference, not a compatible source module. New .NET product logic is disallowed by the repository language profile.
- Inferred: PCM24 and Float32 round-trip in the primary loader/writer adds useful interchange formats without changing existing pack defaults.
- Inferred: restrained PolyBLEP components can improve Organ/Brass edge harmonics without replacing their additive character.
- Unknown: whether Windows/Linux CI will compile and run the added target; local network/toolchain access is unavailable in this authoring environment.
- Unknown: subjective quality across the whole preset library; this change uses numerical regressions and still needs listening review.

## Ten-stage rolling horizon

| # | Outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect repository rules, DSP ownership, import/export and tests | AGENTS, workstream/language maps, Continuity Doctrine, source and CMake reviewed | None; scope confirmed | High | Verified |
| 2 | Define compatible implementation | Keep C++20 DSP, offline-only behavior, PCM16 default and deterministic seeds | Avoid parallel .NET engine | High | Verified |
| 3 | Add reusable PolyBLEP primitive | Bounded sample rate/frequency, resettable phase and alias projection regression | Very high frequencies are deliberately rejected | High | Implemented |
| 4 | Integrate band-limited timbre partials and voice release | Organ/Brass BLEP components, upper partial suppression, smooth voice-window fade | Subjective sound still needs listening review | Medium | Implemented |
| 5 | Extend primary WAV reader | PCM16/PCM24/Float32 parsing, strict RIFF extent, block alignment and finite float validation | Keep source size/frame limits | High | Implemented |
| 6 | Extend WAV writer | PCM16 exact legacy quantization; PCM24 optional TPDF; Float32 fact chunk/headroom; true-peak estimate explicitly opt-in | Estimate is not a certification | High | Implemented |
| 7 | Add regression tests and CTest target | Alias attenuation, round-trip precision, dither determinism, float headroom, malformed RIFF | Native compile not yet available locally | High | Implemented / execution pending |
| 8 | Update documentation and API examples | README index and Studio DSP Quality v1 match actual implementation | Do not claim listening sign-off | High | Implemented |
| 9 | Run build, focused tests and project quality checks | CMake build and CTest on current revision; CI gives platform/revision evidence | Local GitHub DNS/toolchain unavailable; use PR CI | Medium | Pending CI |
| 10 | Review complete diff and deliver through PR | Branch and PR point to current main; merge only after required checks pass | Do not bypass pending/failing checks | High | In progress |

## Implementation boundary

No C#/.NET runtime, NAudio, live audio device, VST/AU host, driver, network or background service was introduced. The C11 compatibility processor and existing mastering implementation remain unchanged. The new format selection is exposed through the existing C++20 `writeWave` API; existing callers and generated packs stay PCM16 unless a caller explicitly opts into another format.

## Evidence to record at completion

- Commit and PR URL.
- Exact CI workflow and CTest results.
- Local checks run or explicit NOT RUN status.
- Remaining listening review and golden-audio fixture work.

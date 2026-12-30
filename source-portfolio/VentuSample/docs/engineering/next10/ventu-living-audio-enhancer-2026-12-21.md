# NEXT-10 — Living Audio Enhancer core integration

**Date:** 2026-12-21  
**Scope:** Native C++20 DSP stage, deterministic VentuSample pack rendering, preset compatibility and evidence.

## Known / Inferred / Unknown

- **Known:** VentuSample owns its offline audio/DSP path in C++20; generatePack routes exports through stochastic processing and then existing mastering; pack v2 and preset v1 schemas reject unknown fields.
- **Known:** masterAudio is the final linked lookahead true-peak limiter. The existing render pipeline derives deterministic seed streams.
- **Inferred:** The new enhancer can be inserted before mastering without changing the WAV/PCM contract when disabled.
- **Unknown until CI:** Full Windows/Linux build outcomes, audio parity and performance under the repository's supported toolchains.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inspect DSP ownership, build graph, mastering, pack schema and preset contract | None | AGENTS, ADR-0002, architecture, CMake and source reviewed | Missing context → retrieve exact source | High | Verified |
| 2 | Define a native streaming API and preserve the C++20 DSP boundary | 1 | LivingAudioEnhancer API documents prepare/reset/processBlock | Avoid .NET port and device-host claims | High | Verified |
| 3 | Implement preallocated saturation, FIR decimation, dynamics, M/S and bounded limiter | 2 | Source compiles and deterministic block tests pass | DSP regression → tighten vectors and bounds | Medium | In progress |
| 4 | Integrate the stage before existing mastering in generatePack | 3 | Export path calls enhancer only when enabled | Failures must stop export without committing modified source | High | Ready |
| 5 | Persist opt-in controls in preset v1 without breaking older presets | 4 | Round-trip and old-preset load tests | Keep new schema fields optional | High | Ready |
| 6 | Extend pack v2 optional manifest schema | 4 | Enabled and disabled manifest shape validation | Do not alter required keys | High | Ready |
| 7 | Add DSP and pack-integration regression tests | 3–6 | Repeatability, ceiling, mono/stereo, invalid input and manifest tests | Deterministic fixtures may expose boundary errors | Medium | Ready |
| 8 | Run focused native build and CTest on supported targets | 7 | Exact compiler/CTest evidence from CI | Local GitHub DNS/build environment unavailable | Medium | Blocked pending CI |
| 9 | Review complete diff and update engineering documentation | 4–8 | Contract, default behavior and limitations documented | Correct any stale manifest/preset references | High | Ready |
| 10 | Merge delivery evidence and refresh next horizon | 8–9 | Commit SHA, CI status and remaining gaps reported | Keep unknown checks explicitly unknown | High | Ready |

## Compatibility decision

The enhancer defaults to disabled. Existing renders, WAV format, seed streams and required pack-v2/preset-v1 fields remain unchanged unless the new switch is explicitly enabled. Enabled renders gain a dedicated deterministic AudioEnhancement seed domain and optional manifest metadata.

## Verification record

Pending implementation and CI. No build or test is reported as passed until it runs against the committed revision.

# Zero-Touch Repository-to-Release Adoption — VentuSample

**Canonical policy:** [Ivan‑VHS Autonomous Repository-to-Release Standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/AUTONOMOUS_REPOSITORY_TO_RELEASE_V1.md)

## Product lane

VentuSample is an offline native C++20 procedural audio and sample-pack workstation using CMake, portable scalar DSP and an optional Qt 6 desktop interface. Its product backend is the actual generation, import/export, preset, transaction, analysis and packaging implementation.

## Existing automation to reuse

- `.github/workflows/ci.yml` — Python contract matrix, native build and application tests.
- `.github/workflows/backend-engineering.yml` — backend and native-core evidence profile.
- `.github/workflows/project-ladder.yml` — cumulative maturity checks.
- `.github/workflows/automation-roadmap.yml` — roadmap and safe-recovery governance.
- Existing release, audio-evidence, Reaper integration and native-audio workflows remain authoritative.

## Release evidence

A candidate must demonstrate deterministic seed behavior, bounded PCM/WAV import and export, pack-manifest integrity, DSP and effect-chain tests, preset persistence, transactional commit/rollback and native desktop builds for every claimed target. The exact source SHA and produced package hashes must be recorded.

## Backend and safety boundary

VentuSample is an offline processing product. Do not introduce an unnecessary hosted backend, network listener, database, always-on daemon or real-time audio-device host. Do not claim low-latency device playback, third-party plugin hosting or physical audio I/O unless those capabilities are implemented and verified. Offline deterministic output and explicit format/resource bounds are product strengths that must be preserved.

## Zero-touch blocker policy

The coordinator can automate deterministic build/test and candidate packaging. Missing Qt/OS toolchains or target evidence blocks the relevant platform claim without invalidating unrelated verified targets. A release candidate must not silently broaden the supported runtime or device scope.

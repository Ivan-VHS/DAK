# Ventu — Cross-Platform Desktop Product and First-Release Target

## Product objective

Ventu is a cross-platform desktop sound/sample workstation built around deterministic offline generation and processing. The product target is Windows, Linux and macOS, with a native desktop workflow—not merely a portable engine or optional UI source.

## First-release user journey

1. Install a native package on a supported OS and launch Ventu.
2. Create or load a session with a seed and documented profile.
3. Generate or import bounded PCM audio and preview the result.
4. Apply a supported offline processing chain with explicit limits.
5. Export WAV assets and a versioned pack manifest, then reopen the pack.

## Delivery scope

- Qt desktop UI connected to the actual C++20/C11 audio engine.
- Session save/load, generation controls, source import, preview/playback, processing status, cancellation and export.
- Platform-specific packaging for Windows, Linux and macOS; dependencies and unsupported features documented per OS.
- Deterministic render tests, sample-peak/RMS checks, import/export round-trip and clean install/launch smoke tests.
- No real-time DAW, VST/AU hosting or device-driver claims unless separately implemented and verified.

## Release gate

Each OS claim requires a build artifact and smoke-test evidence on that OS (native runner or documented reproducible test). Qt absence must fail the desktop release job clearly rather than silently produce a core-only product.

## Definition of first release

A user on each declared OS can install Ventu, create or reopen a session, render and export a repeatable sample pack from the desktop application.
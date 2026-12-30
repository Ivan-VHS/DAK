# ADR-0005: Local Playback Deck and waveform preview boundary

- **Status:** Accepted
- **Date:** 2026-12-21
- **Scope:** Qt desktop local audio-file playback, sample audition and bounded PCM16 waveform preview

## Context

VentuSample's C++20/C11 engine remains the authority for deterministic offline generation, DSP, analysis and print. The Qt desktop already exposed a playback dialog, but the queue and file scan were unbounded, there was no local playlist persistence or output-device selector, and generated WAV files had no in-app waveform preview.

Listening to generated samples should not require leaving the workstation. This is a user-facing local-file playback capability, not a new DSP engine or an expansion into a real-time DAW.

## Decision

Extend the existing single `AudioPlayerDialog` with:

- A queue capped at 512 local audio files, canonical-path deduplication, supported-extension filtering and folder scanning capped at 10,000 entries.
- Play/pause/stop/previous/next, position seeking, elapsed/duration display, volume, mute, playback speed, shuffle and repeat off/all/one.
- Selection from currently available Qt Multimedia output devices, with a system-default option and output refresh when devices change.
- Local M3U/M3U8 import/export. Playlist input is capped at 1 MiB, path lines at 4 KiB and the queue at 512 entries. Remote URL entries are rejected. Playlist output uses QSaveFile and relative local paths.
- Drag-and-drop of local audio files and folders.
- An asynchronous min/max waveform envelope for WAV files accepted by the existing bounded PCM16 WAV reader. The UI preview is capped at 1,800 columns, uses request IDs to discard stale worker results and never mutates source samples.

The C11 envelope helper is additive and does not change the C++20 renderer, WAV serialization or offline DSP behavior.

## Boundaries

1. Playback uses QMediaPlayer/QAudioOutput and the system Qt Multimedia backend for user-selected local media. Codec support depends on the installed platform backend.
2. This does not implement microphone/line-in recording, an in-process real-time DSP callback, multitrack arrangement, DAW transport, VST/AU hosting, cloud streaming, arbitrary URL playback, audio-driver installation or low-level hardware control.
3. The offline renderer never consumes this player's output and its seeds, sample buffers, render receipts and output formats remain unchanged.
4. Waveform preview is limited to WAV accepted by the existing bounded PCM16 decoder. It is not a general decoder or audio-analysis replacement.
5. The portable core remains buildable without Qt; the Playback Deck is compiled only when the Qt desktop and Qt Multimedia modules are available.

## Verification

- C11 waveform regression coverage checks mono/stereo min/max envelopes, source preservation, invalid dimensions, non-finite PCM and alias rejection.
- Qt widget tests cover local queue insertion/deduplication, extension filtering, local M3U round-trip, remote playlist rejection, removal and clear behavior.
- Qt-enabled Linux and Windows CI builds and executes the player test target.
- Physical audio-device output and codec matrix remain platform smoke tests; CI does not claim acoustic verification.

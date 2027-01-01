# Offline multitrack projects v1

## Scope

VentuSample remains a local, deterministic, offline audio workstation. This feature adds an editable multitrack project container and offline mixer on top of the existing C++20 renderer and WAV/MIDI contracts. It does not add a cloud dependency, a live audio-device path, a real-time DAW engine, or a VST/AU host.

## Project model

A project contains 1–32 tracks. Each track has a stable ASCII ID, display name, audio part, gain (-60..+12 dB), pan (-1..+1), mute and solo state, and up to 64 clips. Clips use the project sample rate and mono/stereo floating-point buffers in memory. Clip placement is measured in frames. The complete timeline is bounded to 20 million frames; in-memory clip audio is bounded to 512 MiB.

The initial CRATE arrangement creates three independent lanes from the existing deterministic generator:

- Drums — procedural kick, snare, hats and percussion.
- Bass — synthesized low-frequency part.
- Melody — chord and phrase generator, with an optional imported source WAV incorporated into the melody lane.

The addAudioTrack API adds additional mono/stereo PCM lanes. Mono lanes are converted to dual-mono when persisted as WAV. Track mixer controls are applied during offline stem/master rendering. A project with any unmuted solo tracks renders only those solo tracks.

## Project package

A .vsp project is a self-contained directory:

~~~text
Project.vsp/
  project.vsp
  audio/
    drums_0.wav
    bass_0.wav
    melody_0.wav
  stems/
    drums.wav
    bass.wav
    melody.wav
  renders/
    master.wav
    arrangement.mid
~~~

project.vsp is a versioned, bounded line-oriented manifest. It contains generator parameters, track controls, clip positions and MIDI note events. It contains no executable content. The audio folder contains editable source clips; stems contains independent stereo PCM16 renders; renders/master.wav is the summed stereo master; and arrangement.mid is Standard MIDI File type 1 with conductor, drums, bass and melody tracks when note data exists.

Export stages the complete package in a sibling temporary directory and publishes it by a final directory rename. An existing destination is never overwritten. Import rejects symbolic-link media, unknown manifest records, invalid IDs, malformed note events, out-of-range clips, oversized files, unsupported versions and invalid project parameters.

## Offline rendering

The project mixer sums clips using per-track gain and equal-power pan, applies a deterministic master peak guard at -0.18 dBFS when the mix would exceed that ceiling, and carries musical note events into the MIDI export. Each WAV stem is rendered separately from its source clips. Muting or soloing a lane affects the master render; individual stems remain printable for later mixing.

All processing is local. No account, token, network request, cloud inference endpoint, external model or paid credit is required. Existing optional integrations remain opt-in and are not part of the project render path.

## Build and verification

Build without Qt:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The ventusample-offline-arrangement-project test covers seeded project creation, lane separation, MIDI part events, WAV stems, the master render, project save/load, MIDI-note round-trip, track mute/solo, mono audio-lane import, path-ID validation and refusal to overwrite an existing package.

## Current boundary

The current desktop workflow creates and reopens packaged offline arrangements and exposes track/package information. It is not yet a full visual clip-grid editor: arbitrary drag-and-drop clip editing, automation lanes, plugin insertion per track, time-stretch editing, live recording, device transport and VST/AU hosting remain outside this feature.

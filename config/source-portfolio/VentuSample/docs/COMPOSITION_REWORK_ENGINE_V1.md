# Composition Rework Engine v1

Composition Rework is a long-form musical sample renderer in the VentuSample C++20 core. It is a separate target from One-Shot Kit and from the existing short pattern generator.

## What it prints

A render is a 4-, 8- or 16-bar musical passage. The standard 8-bar form moves through Intro, Theme, Build, Hook, Break and Outro. The 16-bar form expands that arc with a longer theme, a build, a main hook, a breakdown and a return. The energy and layer density change with the section rather than repeating one identical bar.

The engine creates coordinated musical roles:

- Harmony: diatonic four-note chord voicings and sustained keyboard layers.
- Main Motif: a recurring melodic phrase with phrase-level note changes and hook lift.
- Bassline: chord-aware roots, fifths, passing tones and short pickups.
- Drum Break: kick, snare, ghost notes, swung hats, open-hat accents and section fills.
- Vinyl Texture: restrained, seeded noise and slow movement.
- Source Rework: optional user-supplied audio, phrase-sliced and rearranged in a non-sequential 0-2-1-3 / 4-6-5-7 order with edge fades and pitch-linked varispeed.

The mix is deterministic for the same options and seed. Each musical layer is exported as its own stereo WAV stem. The combined mix also carries MIDI events for drums, bass and pitched parts.

## API

Include composition_rework.hpp and call renderCompositionRework(options, sourceAudio). The returned result contains the stereo mix, named stems, arrangement markers and a structured error string. Send the mix and stems to the existing writeWave function; send mix.midiNotes through writeMidi when a MIDI sidecar is needed.

## Bounds and limitations

- BPM: 60–190; length: 4, 8 or 16 bars; output rate: 22.05–48 kHz.
- Source: mono/stereo PCM audio already decoded to AudioBuffer; at least 32 frames and no more than 20 million frames.
- Pitch shifting uses varispeed, so pitch and playback speed move together. This version is not a phase-vocoder or transient-preserving time-stretcher.
- Source slicing is phrase-level and deterministic. It does not claim automatic chord, key, BPM, instrument or section transcription from imported recordings.
- The engine does not copy third-party recordings into the repository. Only user-selected source material is processed; users remain responsible for having rights to the source.
- Rendering is offline. No audio device, microphone or real-time callback is touched.

Composition Rework is intended to make a ready-to-audition musical phrase, not to make a long one-shot or to label isolated hits as a sample.

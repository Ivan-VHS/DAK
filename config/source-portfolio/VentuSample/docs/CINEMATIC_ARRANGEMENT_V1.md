# Cinematic arrangement and musical timebase v1

**Status:** portable musical timebase and a versioned, atomic timebase-project store are implemented; desktop arrangement editing, media registry and multitrack DAW behavior remain future integration work.

## Source composition observations

The two user-supplied remastered references were inspected as stereo 48 kHz audio:

| Reference | Duration |
|---|---:|
| Captain's Overture (Remastered) | 191.52 s |
| Captain's Overture 2 (Remastered) | 204.60 s |

The second reference is 13.08 seconds longer. Their broad energy envelopes share a long-form contour: a comparatively forceful opening, a less dense middle passage, a renewed energy rise in the later portion, and a gradual ending. The two renders also differ in average level and spectral balance.

Tempo estimation did not converge on one reliable pulse for either full arrangement. That is expected for cinematic writing with sustained layers, attacks, transitions and changing rhythmic density. A single guessed BPM would be a poor project-wide grid. The resulting engineering decision is to support a tempo map and explicit meter changes. The analysis does not claim exact automatically detected section boundaries, a definitive key, source stems or instrument identities.

The audio files are reference material only. They are not copied into the repository, embedded in tests or redistributed by VentuSample.

## Musical timebase contract

The new standard-library-only C++20 module is `src/musical_time.hpp` and `src/musical_time.cpp`.

- **Resolution:** 960 ticks per quarter note (PPQ).
- **Tempo:** finite 20–400 BPM; up to 1,024 ordered changes. A populated map starts at tick zero.
- **Meter:** numerator 1–32 and denominator 1, 2, 4, 8 or 16; up to 256 ordered changes. A meter change must land on a bar boundary under the preceding meter.
- **Sections:** up to 8,192 strictly ordered markers, with bounded labels and Intro, Theme, Build, Impact, Break, Finale, Outro and Custom categories.
- **Timeline bounds:** sample rates 8–192 kHz and a bounded horizon of 8,192 four-quarter-note bars.
- **Coordinate conversions:** tick to frame, frame to tick, tick to bar/beat/tick and bar/beat/tick to tick. Conversion uses extended precision and nearest-frame rounding, with checked ranges.
- **Compatibility:** empty tempo/meter maps use the timeline's explicit fallback tempo and meter.

The model validates untrusted map data before conversion. Invalid ordering, unsupported meters, non-finite tempo, out-of-range positions and malformed labels fail closed.

## Suggested arrangement language

The reference compositions suggest that Ventu should make long-form structure easy to describe without pretending that an algorithm has discovered the score. A producer can place named markers such as:

1. **Intro / Opening texture** — establish atmosphere and tonal bed.
2. **Theme** — introduce the principal motif or recurring harmonic identity.
3. **Build** — add layers, rhythmic motion and register while controlling density.
4. **Impact** — bring the broadest ensemble and strongest rhythmic weight forward.
5. **Break** — remove selected layers and leave space for contrast.
6. **Finale / Return** — restate or expand the theme with a final peak.
7. **Outro** — let percussion and sustained tails resolve deliberately.

A possible track palette is sustained strings or pads, low strings, brass/impact accents, a lead motif, bass/sub, percussion, transition effects and a dedicated print/reference lane. This is a creative production suggestion, not an instrument transcription of either supplied file.

## Integration boundary

The first durable project slice is `ventusample.arrangement-timebase.v1`. It persists sample rate, fallback tempo/meter, ordered tempo and meter maps, and named section markers. Unknown schema versions and fields, malformed maps, unsupported section categories and files larger than 1 MiB are rejected. Saving uses Qt `QSaveFile` atomic commit semantics. This is a timing/structure document, not a complete DAW project.

This slice remains separate from the existing frame-addressed renderer and the multitrack DAW proposal. It does **not** yet:

- persist tracks, clips, media paths, plugin state, automation or undo history; or
- drive the DAW transport, clip snapping, waveform editor, MIDI scheduler or automation lanes;
- perform automatic BPM/key/transient/section detection;
- import MP3 or perform high-quality time-stretching;
- claim a finished desktop DAW or hard-real-time device behavior.

The next safe sequence is project schema and migration policy, media registry/relinking, atomic save/autosave/recovery, undo/redo, then tick-aware clip editing and region/loop/punch tools. MIDI event playback/recording, instruments and piano roll should follow an explicit event-buffer and processor contract. Plug-in state, plugin delay compensation, sidechain/multi-bus VST3 and measured hardware latency/xrun qualification remain separate gates.

## Cross-repository ownership

The music-domain implementation stays in VentuSample. Other Ivan-VHS repositories can strengthen the surrounding engineering without taking ownership of the audio engine:

| Repository | Largest aligned contribution | Boundary to preserve |
|---|---|---|
| Reaper | Typed production plans, reproducible orchestration and explicit policy/diagnostics | Reaper remains the programming language/toolchain; no DSP duplication or DAW identity |
| Pytyliki | Repeatable CPU/ISA/memory profiling and benchmark evidence for supported builds | Read-only diagnostics; no migration of Ventu audio DSP |
| DAK | Future host/platform adapter contracts and MORA workflow integration | Experimental kernel and host shell remain distinct; no false driver/device claim |
| OPlague | Read-only inventory and trust evidence for installed software/device surfaces | Never execute or automatically load VST modules through the inspection tool |
| MEMENTO | Versioned local-first work items and recovery metadata after Ventu's project schema stabilizes | No hidden wall-clock reads, background polling or implicit remote sync |
| Ynifed | Durable architecture decisions, dependency maps and evidence maturity across repositories | Read-only topology analysis; no remote repository mutation from YNI |
| Kaskad | Exact arithmetic and independently reviewed timing/formula research where applicable | Mathematical evidence remains separate from runtime behavior and conjectures remain conjectures |

This table is a scope map, not a claim that these cross-repository integrations have already been implemented. No audio modules are copied into peer repositories.

## Verification

The focused test executable is registered as `ventusample-musical-time` in CTest. It covers fallback timing, variable tempo, meter changes, section marker validation, malformed maps and tick/frame round trips. The module is compiled as a standalone C++20 library and is included in the repository's warning and sanitizer target lists.

The arrangement-store Qt test covers round trips, unknown schema/field rejection, malformed tempo/meter/section data, atomic file save/load and the file-size limit. A successful focused compile/test does not certify the full repository build, desktop arrangement editing, audio-device behavior or the separate DAW branch. Those remain CI and hardware validation gates.

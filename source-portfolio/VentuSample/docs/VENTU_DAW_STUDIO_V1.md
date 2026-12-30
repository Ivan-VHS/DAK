# Ventu Session Studio v1

Ventu Session Studio is the offline multitrack production workspace inside VentuSample. It reuses the existing musical clock, built-in Audio Suite processors and WAV decoder; it does not replace the sample-pack generator.

## Included in this implementation

- Audio and MIDI tracks with bounded project sizes and unique track identifiers.
- Non-destructive WAV clips referencing source files on disk, including source range, timeline position, gain and fade metadata.
- MIDI clips with editable note events in the Piano Roll table: pitch, velocity, channel, bar, beat and duration.
- Timeline selection and sixteenth-note clip movement, with undo/redo snapshots.
- Track mute, solo, gain and pan controls.
- Track and master insert chains using the built-in offline DSP catalog, with per-insert Amount/Wet/Rate/Tone/Width controls and insert removal.
- Gain automation points interpolated over the musical timeline.
- Versioned `.ventudaw` JSON project save/load with structural validation and atomic file replacement.
- Offline stereo mixdown to PCM16, PCM24 or IEEE Float32 WAV, plus Standard MIDI File type 1 export with tempo and meter metadata.
- Optional audition of a completed mixdown in Ventu's existing Qt Multimedia file player.
- Render report with frame count, sample rate, peak, RMS, clipped-signal flag and rendered track/clip/note counts.

## Render and project contracts

The project timeline uses the existing 960-PPQ `MusicalTimeline` model. Tempo and meter maps are supported by the core renderer and MIDI export. The current desktop inspector edits the fallback tempo; advanced tempo-map and meter-map editing are not yet exposed in the interface.

Audio sources are referenced by path rather than copied into the project. The project stores source sample rate and frame range, and the renderer revalidates the file when opening it for a render. Moving a project between computers therefore requires keeping its source audio files available at their referenced paths.

Rendering is deterministic for identical source files, timeline, built-in processors, settings and platform arithmetic. MIDI notes currently use Ventu's built-in local subtractive-style reference voice. This is a usable local instrument path, not a sample-library player or a claim of acoustic instrument realism.

## Explicit non-goals and unverified surfaces

- Live audio-device input/output, low-latency monitoring and recording are not provided by this offline implementation. The existing player can audition a rendered WAV file after export; it is not a live DAW transport.
- It does not host third-party VST, VST3 or Audio Unit binaries. Insert effects are the built-in Ventu offline processors.
- It does not claim plugin sandboxing, device-driver integration, external control-surface support or sample-accurate realtime automation.
- Current UI offers a clip arrangement and tabular Piano Roll editor; dedicated waveform rendering, piano keyboard/step-grid editing, clip comping, take lanes, tempo-map UI, time-stretch and advanced spectral editing remain follow-on work.

These boundaries follow the repository's offline-first CrateGraph architecture. A realtime engine or external plugin host requires a separately specified and tested subsystem, not a UI label or placeholder.

## Build and tests

The engine is added to `ventusample_core`; the Qt 6 desktop adds the Session Studio dialog when Qt Widgets is available. The `ventusample-offline-daw-engine` CTest covers project validation, WAV clip rendering, mixer gain, local MIDI synthesis, Standard MIDI File round-trip parsing and PCM16/PCM24/Float32 WAV import/export.

Run the focused test with:

```sh
cmake -S . -B build -DVENTU_BUILD_TESTS=ON
cmake --build build --target ventusample_daw_engine_tests
ctest --test-dir build --output-on-failure -R ventusample-offline-daw-engine
```

Install Qt 6 Widgets to build the desktop UI. This implementation does not add a Qt Multimedia dependency to the renderer.

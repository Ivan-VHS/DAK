# Game and OS audio packs

The game-audio pack renderer is a standalone C++20 offline tool. It is deterministic for a fixed seed and does not add cloud inference, network access, live audio-device access, or operating-system configuration changes to VentuSample.

## What it generates

A default run creates 22 original procedural WAV assets:

- **Music:** a 120-second arrangement named *Apex of Dusk*, structured as intro, build, main theme, bridge, finale and outro.
- **Stems:** full stereo strings, lead, bass, percussion and atmosphere stems, plus the complete stereo master.
- **Game effects:** sword swing, blade impact, explosion, energy charge/release, stone footsteps, a loopable industrial ambience bed and portal opening.
- **Duck OS sound theme:** startup, shutdown, notification, success, warning, error, navigation and selection cues.

All files are stereo 48 kHz PCM24 WAV. A versioned JSON manifest records the seed, arrangement settings, measured sample peak/RMS, file duration and loop metadata. The output folder is staged and published by rename; an existing pack is never overwritten.

## Build and run

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
    cmake --build build --target ventusample_game_audio_pack ventusample_game_audio_pack_tests --parallel
    ctest --test-dir build -R ventusample-game-audio-pack --output-on-failure
    ./build/ventusample_game_audio_pack ./exports "VentuSample AAA Starter Pack" 20261219 6

The last argument is bars per arrangement section (1–6). Six bars per section produce a 48-bar, two-minute cue at 96 BPM. Lower values are useful for fast previews.

## Pack layout

    music/
      main_theme_full.wav
      stems/
        strings.wav
        lead.wav
        bass.wav
        percussion.wav
        atmosphere.wav
    game/
      combat/
      energy/
      movement/
      environment/
    duck-os/
    game_audio_manifest.json

The native audio CI workflow builds the tool, runs the deterministic/format tests, renders the default pack and uploads it as the ventusample-aaa-game-and-os-audio Actions artifact.

## Production boundary

This is original **procedural starter content**, not neural text-to-audio and not a claim of final AAA mix approval. It gives a game team clean, editable stems and a coherent first-pass sound library. Final shipping use still needs project-specific composition, human listening review, mix/master decisions, loop-boundary checks in the target engine, loudness and true-peak targets, middleware integration, and platform accessibility/compliance review. OS entries are sound-theme files only; the tool does not install them or edit OS settings.

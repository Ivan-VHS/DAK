# Potreby music assets

The selected six original MP3 files in `Audio/MP3/` are the active v0.4.0 game soundtrack. Their byte identity, source paths, durations and SHA-256 values are recorded in `Manifests/audio-source-library.v1.json`. Use the exact manifest names and keep every MP3 byte-for-byte.

## In-game theme assignment

| Game context | Track |
|---|---|
| Main menu, Training screen, Gallery | SAMBO — Arcade Fighting Anthem |
| Factory Yard | Boss Stage Protocol |
| Night Bridge, Tower Rooftop | Slavic Raijin |
| Arcade Hall, Neon Dock | SAMBO — Arcade Fighting Anthem |
| Harbor Crane | Boss Stage Protocol 2 |
| Underground Ring, 16-Bit Rooftop | Terminal Knockout |
| Metro Depot / final Arcade stage | Terminal Knockout 2 |

The native C++20/X11 host selects one theme from the current screen/mode/arena, keeps it through planning, combat and results, pauses it with the match, and starts the next theme only after stopping the previous player. Tracks loop at end-of-file. Press `F10` to toggle music.

## Runtime

Music playback uses the system `ffplay` executable from FFmpeg. If it is not installed or the audio file is missing, the game remains playable and reports the playback issue to stderr. Set `POTREBY_MUSIC_DIR` to override the music directory or `POTREBY_FFPLAY` to override the player executable.

The six user-selected tracks are installed by local `cmake --install` builds by default. Official CI release packaging keeps user-supplied MP3 payloads excluded until their redistribution rights have been independently cleared. Potreby contains playback integration only; audio production and DSP remain owned by VentuSample.

The second upload of `Terminal Knockout 2 (Remastered)` was byte-identical to the first and is represented once.

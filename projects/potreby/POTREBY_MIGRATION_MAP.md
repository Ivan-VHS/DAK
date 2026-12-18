# Potreby — consolidated migration map

## Version lineage

| Source increment | Work retained in Potreby | Merge interpretation |
|---|---|---|
| Ponble 0.2.0 | Native C++20/X11 fighter, deterministic resolver, roster seed and arenas | Only complete C++ source snapshot currently available in Library; retain as reference |
| Ponble 0.3.0-alpha | Fighter/arena JSON, generated C++ data, C11 PCM16 writer, seeded balance simulation, CSV/SQLite/HTML reports, replay v1 and FPS cap | Required data/tooling direction; later full source files are unavailable in the current Library snapshot |
| Ponble 0.4.0-alpha | Four authored MP3 tracks, 41 WAV resources in the build report, event-routed music/SFX and fighter signature effects | Merge into one game-owned audio subsystem; never move tracks to DAK system audio |
| Ponble 0.4.1-alpha | Inkbound visual pass, four hand-inked sprites, cel-shaded fallback, nine arena backgrounds and metallic HUD | Preserve fighting-game visuals and fallback behavior |
| Ponble 0.5.0-alpha | D/R, stamina, Momentum, Overdrive, timed Perfect Guard, Clash, hazards on cells 3/6, replay v2 and balance evidence | Latest documented combat baseline; source-level merge awaits the full 0.5.0 tree |
| Ponble 0.5.0 Windows kit | Win32/GDI path, Windows audio process adapter, profile location, static MSVC runtime and packaging scripts | Build-kit specification only; actual Windows compile/PE execution was not performed |
| Pondl Music Pack v1 | Six unique MP3 assets with durations, technical metadata and SHA-256 | Re-register under Potreby; preserve original MP3 bytes |

## Canonical combat baseline

- 16 fighters, 9 arenas and 18 Day/Night palette variants;
- up to 10 raw inputs packed into 8 cells;
- P/K/G/F/D/R command set;
- stamina spending/recovery and exhaustion behavior;
- Momentum threshold 100; next attack gets +25% damage and +1 priority; meter returns to 35;
- Perfect Guard in the final 200 ms of a cell;
- Clash: 82% damage for both equal-priority attacks;
- arena hazards in cells 3 and 6: damage, stamina drain, positional push, Momentum pressure or time-fracture effects;
- replay v2 records HP, stamina, Momentum, hazard and per-cell event summaries.

The documented 0.78-second cell cadence remains a game rule of the existing prototype. It is not silently replaced with a 60/120 Hz rollback simulation.

## Audio inventory reconciliation

Two groups remain separate until byte-level deduplication:

1. Four MP3 names from the 0.4.0 pass: `music_arcade.mp3`, `music_championship.mp3`, `music_tactical.mp3`, `music_arcade_alt.mp3`. Their role mapping is known, but the report does not include hashes.
2. Six newer uploads: Boss Stage Protocol (Remastered), Boss Stage Protocol 2, Terminal Knockout (Remastered), Terminal Knockout 2 (Remastered), SAMBO — Arcade Fighting Anthem (Remastered), Slavic Raijin (Remastered). Their durations and SHA-256 hashes are recorded in `assets/music/music-library.v1.json`.

The duplicate Terminal Knockout 2 upload is excluded from the runtime playlist because its SHA-256 matches the retained source. No legacy/new pair is considered duplicate without comparing source-file digests.

## Visual assets: include / exclude

**Include:** fighting-game arena and fighter/HUD materials, Inkbound sprites, cel-shaded fallback and arena illustrations.

**Exclude:** separate side-scrolling platformer/adventure concepts from the Pondl image set. They represent a different genre direction and must not be mixed into the fighting game.

## Evidence and blockers

- Historical 0.5.0 report records GCC Release 11/11 CTest, Clang Release/self-test, ASan/UBSan smoke, X11 startup smoke and a 50,000-match synthetic screening run.
- The 50,000 synthetic matches cover 256 directed matchup cells at about 195–196 samples each. This is regression-screening evidence, not proof of competitive balance.
- The Windows report states that actual Windows compilation and PE execution were not performed.
- Library supplies the 0.2.0 C++ file and later specs/reports, but not the complete 0.5.0-alpha source tree.
- The DAK launcher is registered but cannot launch until the authoritative game source is restored, built and packaged.

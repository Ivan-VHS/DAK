# Potreby roster and Chiptune audio v2

## Canonical fighter-to-voice mapping

Neutral one-shots are assigned to the 15 existing fighter IDs in canonical roster order. The voice pack does not create or rename fighters.

| Slot | Fighter ID | Fighter | Voice preset | Clips |
|---:|---|---|---|---:|
| C01 | `ivan` | Ivan | IRON | 12 |
| C02 | `mora` | Mora | RAZOR | 12 |
| C03 | `kurt` | Kurt | BEAST | 12 |
| C04 | `vita` | Vita | PIXEL | 12 |
| C05 | `r01` | R-01 | RUSH | 12 |
| C06 | `blop` | Blop | BOLT | 12 |
| C07 | `shadow` | Shadow | BRAWL | 12 |
| C08 | `skech` | Skech | ECHO | 11 |
| C09 | `vera` | Vera | SPARK | 10 |
| C10 | `leya` | Leya | VOLT | 9 |
| C11 | `marta` | Marta | NOVA | 9 |
| C12 | `nika` | Nika | FROST | 9 |
| C13 | `boris` | Boris | KATANA | 9 |
| C14 | `max` | Max | GLITCH | 9 |
| C15 | `shcherbaty` | Shcherbaty (Щербатый) | PRISM | 9 |
| | | **Total** | | **159** |

C01–C08 use lower-register sound-design profiles; C09–C15 use higher-register profiles. These labels describe the processing/pitch palette, not the character's identity.

## Runtime behavior

- Game-ready files: WAV, PCM-16 little-endian, 44.1 kHz, mono, center-compatible.
- Directory layout: `assets/audio/voices/<fighter_id>/*.wav`.
- The Qt host preloads one `QSoundEffect` per clip and selects a random clip for each voice event, avoiding the immediately previous clip for that fighter.
- Existing triggers remain unchanged: attack on entry to Active; reactions on entry to Hitstun or Blockstun; KO on entry to KO.
- Missing voice directories are non-fatal; the game continues silently.
- Playback is presentation-only and does not affect combat state, fixed-step timing, simulation PRNG state or replay digests.
- Potreby remains fully offline; no network audio service or device privilege is introduced.

## Import

From the DAK repository root:

```sh
python projects/potreby/tools/import_chiptune_voice_pack.py \
  --pack /path/to/Potreby_GameReady_16bit_Voices_v2.zip
```

The importer accepts either the game-ready ZIP or the full post-production ZIP. It verifies the ZIP CRC and every WAV header, requires the expected per-fighter clip count and checks mono PCM-16 at 44.1 kHz. It then writes the files to stable fighter-ID directories and generates `data/audio.v2.import-report.json`.

CMake builds the Qt host against Qt Multimedia and installs imported files under `share/potreby/audio/voices`. If no voice bank is present, the host logs a warning and starts without voice playback.

## Simulation and ownership

`POTREBY_ROSTER_COUNT` remains 15; `POTREBY_FIGHTER_COUNT` remains 2 because one offline match contains two fighters. Reaper owns legal action admission, Potreby C17 owns combat state and resolution, HopeYouRise owns the shared fixed-step/presentation substrate, and the Qt host owns playback.

Voice playback stays outside `potreby_match_step()`; the random choice affects sound variation only, never match state or deterministic replay.

## Separate art pipeline

The sound-bank mapping does not promote concept artwork into production sprites. Sprite atlas import, animation clips and visual regression remain separate release gates.

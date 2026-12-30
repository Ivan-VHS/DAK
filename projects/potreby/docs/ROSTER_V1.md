# Potreby canonical roster v1

Potreby has 13 selectable fighter definitions and two simultaneous fighter slots in one match.

| Slot | Fighter ID | Display name |
|---:|---|---|
| 01 | `kurt` | Kurt |
| 02 | `vita` | Vita |
| 03 | `r01` | R-01 |
| 04 | `blop` | Blop |
| 05 | `shadow` | Shadow |
| 06 | `skech` | Skech |
| 07 | `vera` | Vera |
| 08 | `leya` | Leya |
| 09 | `marta` | Marta |
| 10 | `nika` | Nika |
| 11 | `boris` | Boris |
| 12 | `max` | Max |
| 13 | `shcherbaty` | Shcherbaty |

The canonical source is `data/fighters.v1.json`; the asset registry is `assets/assets.v1.json`. `POTREBY_ROSTER_COUNT` is 13 and `POTREBY_FIGHTER_COUNT` is 2. These constants describe different contracts and must remain separate.

Retired fighter concepts and their dedicated SVG masters are absent from active game content. Concept strips are preview-only; they are not production sprite atlases and must not be wired into the runtime as finished artwork.

Potreby contains no audio module, voice profiles, or Qt Multimedia dependency. Audio production remains outside this game module.

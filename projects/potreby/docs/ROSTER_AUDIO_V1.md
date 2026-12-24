# Potreby roster and audio v1

## Canonical fighter order

| Slot | Fighter | Audio assignment |
|---:|---|---|
| 01 | Kurt | `potreby.audio.kurt` |
| 02 | Vita | `potreby.audio.vita` |
| 03 | R-01 | `potreby.audio.r01` |
| 04 | Blop | `potreby.audio.blop` |
| 05 | Shadow | `potreby.audio.shadow` |
| 06 | Skech | `potreby.audio.skech` |
| 07 | Vera | `potreby.audio.vera` |
| 08 | Leya | `potreby.audio.leya` |
| 09 | Marta | `potreby.audio.marta` |
| 10 | Nika | `potreby.audio.nika` |
| 11 | Boris | `potreby.audio.boris` |
| 12 | Max | `potreby.audio.max` |
| 13 | Shcherbaty (Щербатый) | `potreby.audio.shcherbaty` |

The retained 13 identities are the active canonical roster. Audio assignments for retired characters have been removed from the active audio profile. No unnamed portraits are promoted into the roster.

## Match size vs roster size

`POTREBY_ROSTER_COUNT` is 13 and controls the selectable fighters. `POTREBY_FIGHTER_COUNT` remains 2 and controls the number of fighters in one offline duel. These constants represent different contracts and must not be merged.

## Combat profiles

The runtime and `data/fighters.v1.json` provide each fighter with individual health, movement speed, accent color and Light / Heavy / Special frame data. `potreby_fighter_at()` exposes stable roster order; `potreby_fighter_find()` resolves the canonical id. All definitions are checked by the combat test target.

## Character voice effects

The source upload `16-Bit Grunts.wav` is 48 kHz, stereo, PCM-16 and 39.92 seconds. It was rendered into 13 short, character-specific, pitch-shaped 12 kHz mono PCM-16 WAV clips stored as base64 payloads in `assets/audio/voice-bank.v1.json`. The Qt host decodes them into its local cache and loads them through Qt Multimedia.

The voice for each character plays on entry to Active (attack), Hitstun, Blockstun or KO. Playback is an audiovisual side effect only: it is outside `potreby_match_step()`, the state digest and `.rpl` replay stream. The game remains offline and does not access a sound server or network service beyond the native Qt Multimedia backend.

## Art status

`data/fighter-art-index.v1.json` preserves the 4×4 portrait tile order from the saved concept poster, including Shcherbaty at atlas index 14. The concept poster is not a production animation atlas. Sprite entries remain `awaiting_source_art` until approved full-body frame sheets are bundled and validated.

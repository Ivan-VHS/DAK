# Potreby roster audio v1

## Voice bank

The canonical audio bank contains one clip for every selectable fighter, in the roster order defined by `data/audio.v1.json`. Fighter clip asset IDs are stable in the range `1001–1015`.

Source: `16-Bit Grunts.wav`, 48 kHz stereo PCM16, SHA-256:
`18b414149c7f2efb5371004e00cacc1bc64818135380d1bcb64c5ab9f83138c4`.

Preparation: split the source into 15 roster-ordered time windows, select the strongest 200 ms RMS segment in each interval, apply a character-specific pitch offset from −1.96 to +1.96 semitones, convert to 48 kHz mono PCM16 and apply 8 ms fades at both edges. The resulting voice clips are embedded in `assets/audio/voice-bank.v1.json`.

## Effects bank

Three short impact variants are bundled in `assets/audio/effect-bank.v1.json`:

| Asset | Variant | Source |
|---:|---|---|
| 2001 | Classic arcade impact | `hit_heavy_classic_arcade.wav` |
| 2002 | Neo-digital impact | `hit_heavy_neo_digital.wav` |
| 2003 | Heavyweight cinematic impact | `hit_heavy_heavyweight_cinematic.wav` |

## Playback rules

The Qt host observes fighter state transitions only after `potreby_match_step()` has completed. Attack, block, damage and KO cues are submitted to the DAK mixer as audiovisual side effects. No audio operation is performed inside the combat resolver, replay writer or state digest. Device or asset failure never changes the outcome of an offline match.

The game uses a 48 kHz mono clip bank, rendered to stereo PCM16 by the shared DAK mixer. Qt 6 Multimedia is optional at configure time; when it is not installed, the game remains playable without audio.

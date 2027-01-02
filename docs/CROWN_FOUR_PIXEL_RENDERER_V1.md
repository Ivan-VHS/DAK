# CROWN//FOUR pixel renderer v1

This document records the native presentation contract implemented by DAK's Illidia CROWN//FOUR game.

## Canvas and scale

- Logical canvas: **320 × 200**.
- Scale: positive integer factors only; the viewport is centred when the window aspect ratio leaves unused space.
- Antialiasing, text antialiasing and smooth pixmap transforms are disabled.
- Drawing uses integer-aligned pixel rectangles and a fixed 16 × 16 board tile.
- The renderer does not apply blur, bloom, chromatic aberration, scanlines, film grain, sharpening or creative LUTs.

## Locked eight-color palette

| Name | Value | Use |
|---|---|---|
| Ink | `#08090D` | Background, outlines and deepest details |
| Red | `#A62534` | Board, opponent accents |
| Deep red | `#511621` | Opponent panel and dark-piece shade |
| Ivory | `#F2E8CC` | Light board squares and face details |
| Gold | `#FFD400` | Focus, hint, check and title accents |
| Teal | `#1F706F` | Kairo jacket and legal-destination markers |
| Indigo | `#26243F` | Kairo hair, panels and light-piece shade |
| Amber | `#F0AE2B` | Kairo fringe and small arcade details |

No blended alpha overlays are used in the live scene. All visible renderer colors come from this palette.

## Sprite and tile geometry

- Character sprite dimensions: **32 × 48** logical pixels.
- The two character maps are embedded in `crown_four_window.cpp` as 16 × 24 texel rows; each texel is drawn as a 2 × 2 block.
- `.` is transparent. The remaining map symbols resolve to one of the eight palette colors.
- Board tile dimensions: **16 × 16** logical pixels.
- Board dimensions: 5 × 5; piece kinds: King and Tower.
- King and Tower glyphs are assembled from integer-aligned 16 × 16 pixel primitives.

The embedded maps are the current source assets. This repository does not claim that a separate PNG sprite atlas or multi-frame PNG export has been generated.

## Character and privacy boundary

Kairo is a fictional player-side arcade character with indigo hair, an amber fringe and a teal jacket. Its sprite is authored from palette tokens; no personal photograph, likeness target or personal metadata is used.

Madara is presented as a stylized fictional anime rival. The DAK renderer owns the game's original compact pixel rendition and does not load remote art.

CROWN//FOUR remains a separate DAK mini-game. It does not add a fighter, roster slot, atlas entry or combat configuration to Potreby.

## Audio

The optional soundtrack is synthesized locally by `crown_four_audio.cpp` as mono 22.05 kHz PCM, with a 112 BPM repeating chiptune phrase and event cues. Qt Multimedia and a compatible audio output device are optional. No remote audio, downloaded recording or external music-generation service is required.

## Verification

The rules contract is tested by CTest target `native-crown-four-mate-in-four`. It verifies legal player moves, the unique forced opponent replies, check, final mate in exactly four player moves, malformed state rejection and failure atomicity for invalid or off-line input.

The renderer contract is source-level: logical dimensions, integer scale, palette constants, sprite-map dimensions and disabled smoothing are visible in `crown_four_window.cpp`. A passing rules test is not evidence of a packaged desktop release; the full DAK native build and platform packaging must pass separately.

# CROWN//FOUR · DAK Illidia native game

CROWN//FOUR is a compact, deterministic 5×5 chess puzzle for DAK Gaming Center.

## Play
- You play the ivory side as **Kairo**, an original fictional arcade rival.
- Madara's dark king is the puzzle opponent.
- You have exactly four player turns to checkmate.
- Only three piece rules are used: king (one square in any direction) and tower (any unobstructed straight line).
- The dark king makes its forced reply after each correct player move.
- No castling, promotion, en passant, clocks, multiplayer, account, network access or telemetry.

The board is a deliberately authored mate-in-four puzzle, not a general chess AI. A legal move outside the authored line ends the attempt and allows a local retry. Invalid moves are rejected without changing state.

## Controls
- Mouse: select an ivory piece, then select its destination.
- H: reveal the next winning move.
- T: show/hide the three-rule tutorial.
- R: restart.
- Escape: close.
- SOUND: toggle the original procedural 8-bit loop and move/check/mate cues when Qt Multimedia and a supported output device are available.

## Character privacy
Kairo is a new fictional design: short asymmetrical indigo hair with an amber fringe, an angular pixel visor and a teal/charcoal jacket. The character does not reproduce a person's photograph, name, tattoos, jewelry or other personal identifiers.

## Rules and verification
- Canonical game state and legal move validation: `crown_four_rules.hpp/.cpp`.
- Native pixel presentation: `crown_four_window.hpp/.cpp`.
- The puzzle test verifies the complete four-move sequence, each forced reply, legal-move safety, check and final checkmate.
- CTest target: `native-crown-four-mate-in-four`.

## Runtime boundary
The game is hosted by the DAK native Qt 6 desktop and appears in the existing Illidia catalog. It does not add a browser runtime, background service or kernel component. Music is generated locally at runtime; it is not a downloaded or third-party composition. Audio playback is optional when Qt Multimedia or an output device is unavailable.

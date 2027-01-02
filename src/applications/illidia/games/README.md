# CROWN//FOUR · DAK Illidia native game

CROWN//FOUR is a self-contained, deterministic 5×5 pixel-art chess puzzle hosted by the DAK desktop's Illidia Gaming Center.

## Objective

Play the ivory side as **Kairo** and trap Madara's dark king in checkmate in exactly four player moves. The dark king makes its unique legal reply after each of the first three moves.

This is an authored, reduced-rules puzzle—not a general chess engine or standard 8×8 chess. Only kings and rook-like towers are present. Pawns, bishops, knights, queens, castling, promotion, en passant, clocks, multiplayer, accounts, network play and telemetry are intentionally outside this game's scope.

## Controls

- **Mouse:** select an ivory piece, then select its destination.
- **Arrow keys:** move the keyboard cursor around the 5×5 board.
- **Enter / Space:** select a piece or play the cursor's destination.
- **H:** show the next winning move.
- **T:** open or close the three-rule tutorial.
- **R:** restart the puzzle.
- **Escape:** close the game.

Illegal moves are ignored without changing the board. A legal move outside the authored winning line ends the attempt; restart to try again. Hints highlight the move's source and destination without playing it for you.

## Features

- Native Qt 6 pixel-art presentation with a responsive 5×5 board.
- Deterministic king and tower movement, attack, check and checkmate rules.
- A validated four-move winning line and three forced opponent replies.
- Mouse and keyboard play, legal-destination markers, move hints and an in-game tutorial.
- Retry and terminal win/failure states.
- Original procedural 8-bit music and move/check/mate/error cues generated locally at runtime. Audio is optional and remains unavailable when Qt Multimedia or a compatible output device is missing.
- No external assets, remote runtime, user account, telemetry or network dependency.

## Architecture

- `crown_four_rules.hpp/.cpp` owns board state, legal moves, attack detection, checkmate and the canonical puzzle line.
- `crown_four_window.hpp/.cpp` owns Qt presentation, mouse/keyboard input, hints, tutorial and opponent-reply timing.
- `crown_four_audio.hpp/.cpp` owns the optional local procedural soundtrack and event cues.
- `config/catalogs/games.v1.json` registers the game in Illidia.
- `native-crown-four-mate-in-four` verifies the authored line, forced replies, terminal mate and rejection behavior.

## Build and verify

Run from the repository root with Qt 6.4+ and a C++20 compiler installed:

```sh
cmake -S src/desktop-native -B build/crown-four -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/crown-four --target dak-crown-four-rules-tests --parallel
ctest --test-dir build/crown-four -R native-crown-four-mate-in-four --output-on-failure
```

Build the full Illidia host with:

```sh
cmake --build build/crown-four --target dak-desktop --parallel
```

The focused rules test is separate from a full desktop build and does not by itself qualify a packaged desktop release.

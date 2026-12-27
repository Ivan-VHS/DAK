# Potreby — offline-first architecture

## Product contract

Potreby is a local game. A network connection is never required to launch, play, save progress, practice, complete the arcade route, play local versus, browse the gallery, or watch the last saved replay. No account, cloud save, remote matchmaking, telemetry endpoint, remote asset fetch, or online entitlement is part of the game contract.

## Local data

The native host stores player data under `XDG_DATA_HOME/potreby/`; when `XDG_DATA_HOME` is unset it uses `HOME/.local/share/potreby/`. The main files are:

- `profile.dat` — wins, losses, match count, highest unlocked arcade stage, and completed-stage bits.
- `last_match.rpl` — versioned input record for the last completed native round.
- `last_match.log` — readable summary of the recorded round.

The store writes to a temporary sibling file and renames it into place. Versioned records carry a corruption-detection checksum. The original two-counter profile format is migrated on read. A malformed save is quarantined as `.corrupt` where possible; the game can still continue as a session if local storage is unavailable.

The checksum is for accidental corruption detection, not encryption or authentication. Save files contain gameplay progress and button sequences only.

## Replay contract

The replay stores fighter IDs, arena, mode, CPU difficulty, round-start health and player positions, arena damage state, final health, match seed, and both ten-input streams. Playback uses the stored input streams rather than asking the CPU to make new choices. At the end, the engine compares the result and final health with the recorded values and shows a verification state.

The current native presentation is still the tactical ten-input/eight-cell prototype. The file therefore represents the final round that ended the recorded match, not a full series of every round played before a draw. Full match-history replay is reserved for the real-time host integration.

## Determinism boundary

The target combat core remains Reaper `.rpr` with a fixed 60 Hz simulation tick. Rendering time, desktop scheduling, and wall-clock time must not be fed into combat rules. The C++20/X11 host remains a separate tactical presentation prototype until the Reaper runtime adapter is implemented and tested.

## Explicitly out of scope

Online PvP, rollback transport, ranking, matchmaking, accounts, cloud saves, remote telemetry, and network-dependent content are excluded.

# Potreby match replay v1

The active native match writes a portable, line-oriented `last_match.rply` next to the local profile. The existing human-readable `last_match.log` remains available for compatibility.

## Record fields

| Field | Meaning |
|---|---|
| Header | `POTREBY_REPLAY_V1` format marker |
| `game_version` | Exact native game version; verifier rejects a different version |
| `fighter_one`, `fighter_two` | Stable roster indices from the 14-entry v0.4.0 fighter table |
| `arena` | Stable arena index from the nine-entry arena table |
| `seed` | Exact 32-bit seed passed to `ProceduralCombat::start` |
| `plan_one`, `plan_two` | Eight P/K/G actions for each player |
| `ticks` | Exact number of fixed simulation ticks executed by the match |
| `state_hash` | 64-bit FNV-1a fingerprint binding authoritative combat state, random state, plans, counters and retained events to game version, fighter IDs, arena, seed, tick count and winner; reproducibility check, not a cryptographic signature |
| `winner` | `0` for player one, `1` for player two, `-1` for draw |

The writer validates roster/arena ranges, the action alphabet, tick limit, version and winner value; mirror matches are allowed. It writes to a temporary file and renames only after a complete write. The reader rejects unsupported headers, missing/unknown field counts, duplicate keys, malformed values and invalid plans. The replay hash binds the engine-state fingerprint to the version, fighter indices, arena, seed, plans, tick count and winner.

## Verify a replay

After a match, run:

```sh
./build/potreby/bin/potreby --verify-replay ~/.local/share/potreby/last_match.rply
```

The verifier reconstructs the same fighter definitions, plans, seed and 60 Hz combat configuration, runs exactly the recorded number of fixed ticks and compares the final state hash and winner.

A replay is tied to its game version and roster/arena indices. Replays from a future balance/content version require a deliberate migration; the verifier does not silently reinterpret old records.

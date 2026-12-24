# Workbook traceability

| Workbook section | Canonical implementation / status |
|---|---|
| Real-time simulation loop, state machine, directional input | `include/potreby/combat.h`, `src/combat.c` |
| Frame data and move slots | static definitions in `src/combat.c`; mirrored metadata in `data/fighters.v1.json` |
| Hitboxes, hurtboxes, block, hitstun, hitstop | `src/combat.c`, validated by `tests/test_combat.c` |
| 15 fighter identities | `potreby_fighter_roster_count()` and `potreby_fighter_at()` in `src/combat.c` |
| Input buffer, sequence validation | `PotrebyFighter.input_buffer`, `potreby_match_submit_input()` in `src/combat.c` |
| Combo and round logic | `src/combat.c`; regression tests in `tests/test_combat.c` |
| CPU behavior | `src/hyr_ai.c`; ordinary queued masks only |
| Procedural round phrases | `src/round_director.c`; does not confirm hits or mutate combat authority |
| Replay recording/playback | `src/replay.c`; host UI integration remains a separate task |
| 9 arena records | `data/arenas.v1.json`; selectable stage scenes/hazards are not implemented in Qt host |
| Visual pipeline and animation | `docs/visual-standard.md`, HYR clip APIs; authored full roster atlases and host clip consumption remain open |
| Voice/audio | `data/audio.v1.json`, `assets/audio/voice-bank.v1.json`, `assets/audio/fighters/*.wav`; soundtrack not imported |
| Mod hooks, rollback, ranked matchmaking, spectator | roadmap only; not present in this offline build |

## Data quality

Template cells and generated placeholders are requirements-writing scaffolding, not character identities, move data, numeric balance or shipped artwork. Combat defaults must be tuned through matchup tests, not copied blindly from unreviewed tables.

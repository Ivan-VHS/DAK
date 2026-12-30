# Potreby — BO3 match and replay integrity

Status: Reaper reference-runtime module layered directly over the canonical
\`potreby_round_8slots_v2.rpr\` controller.

## Files

- \`source/potreby_round_8slots_v2.rpr\` — authoritative eight-cell round loop.
- \`source/potreby_replay.rpr\` — bounded deterministic checksum fold.
- \`source/potreby_match_bo3.rpr\` — BO3 orchestration, round reset, streak
  aggregation and final replay-hash verification.
- \`tests/test_match_bo3.rpr\` — complete 2:0 and 0:0:3 playback fixtures.

## Replay contract

The replay log is:

    [seed_hash, p1_slots[8], p2_slots[8], frames, expected_match_hash]

Each plan contains exactly eight action IDs supported by the round controller:

- \`0\` — Punch
- \`1\` — Kick
- \`2\` — Guard

Each replay frame is:

    [tick, round_no, dt, p1_slot_idx, p2_slot_idx]

The slot indexes identify the active cursor values **before** the frame is
applied. A cursor advances only when the eight-slot controller resolves a
contact; therefore indexes can repeat across frames while fighters approach
contact. The frame tick is the next logical 60 Hz simulation tick and restarts
at one for each round. Replay frame \`dt\` is stored and replayed as supplied,
bounded to \`0.05\` seconds.

The authoritative step is \`round["step_round"](state, frame[2])\`. Match
orchestration does not reimplement movement, contact, streak or round-outcome
rules; it calls the canonical eight-slot controller.

## Match semantics

- Maximum of three rounds, each limited to 2700 logical ticks.
- Both locked eight-cell plans are reused unchanged in every round.
- HP resets to \`base_hp\`; current and best streak, position, hop state and
  contact latch reset from the supplied base fighters before each round.
- Each round summary records the controller's best streak for both fighters.
- A second round win closes the match immediately (2:0).
- Draws increment \`draws\` only; they do not award either player a win or
  half-point.
- After round three, the side with more round wins wins the match. Equal win
  counts produce \`match_draw\` (including 1:1:1 and 0:0:3).

## Hash construction

The replay digest folds:

1. The replay seed and all eight actions for both players.
2. Every applied frame's tick, round number, duration in microseconds, active
   slot indexes and post-step round fingerprint.
3. Every completed round's outcome, remaining HP, best streaks, ticks used and
   round digest.

The implementation reuses the bounded \`checksum_fold\` function from
\`potreby_replay.rpr\` (modulus 1,000,003). It is an order-sensitive,
deterministic divergence checksum, **not a cryptographic hash or security
signature**. It detects changed inputs or simulation results when replayed
under the same runtime/ruleset; it must not be used for authentication.

## Public API

\`run_match_bo3(base_round, replay_log, base_hp)\` returns:

    [round_no, 3, p1_wins, p2_wins, draws,
     p1_match_best_streak, p2_match_best_streak, outcome, history[3], replay_hash]

Each completed history entry is:

    [round_no, outcome, p1_hp, p2_hp, p1_best_streak,
     p2_best_streak, ticks_used, round_hash]

Unplayed rounds remain empty rows. Match outcomes are
\`ongoing\`, \`p1_match_win\`, \`p2_match_win\` or \`match_draw\`.

\`verify_replay_match(base_round, replay_log, base_hp)\` returns:

    [verified, actual_match_state, expected_hash, diagnostic]

The verifier validates the replay structure, runs the match from the eight-cell
controller, then compares the recomputed final match hash with
\`expected_match_hash\`.

## Tests

Run \`tests/test_match_bo3.rpr\` with the Reaper reference runtime. It exercises
an eight-hit 2:0 match with match-wide streak aggregation, a three-draw 0:0:3
match, and both successful and failed expected-hash verification. The
repository CI workflow installs a pinned Reaper reference runtime and executes
this suite alongside the existing eight-slot acceptance tests.

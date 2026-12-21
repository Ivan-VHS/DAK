# Potreby — Procedural Round Director v1

**Status:** native C17 generation and AI-input playback implemented; host presentation integration remains a separate consumer.  
**Owner:** `Ivan-VHS/DAK`, `projects/potreby/`.  
**Playable fighters:** Ivan (ID 1) and Mora (ID 2).  
**Simulation:** deterministic 60 Hz C17 combat runtime.  
**Policy companion:** Reaper predicates in `policy/round_director_policy.rpr`.

## What is generated

The director creates a reproducible cinematic phrase over an eight-slot rhythm grid. A phrase fills 3–8 slots; it does not fabricate eight damaging moves. Each occupied slot receives an authored candidate: Hand, Leg, Guard, Footwork or Breath. Hand/Leg are presentation/action categories and must be explicitly mapped by the active fighter's authored move catalogue. The generic `LIGHT`, `HEAVY` and `SPECIAL` move definitions are not silently reinterpreted as anatomical actions.

The generator emits:

- selected candidate and motif IDs;
- slot index, start tick and duration;
- strong/weak accent marker;
- a 20% transition blend window;
- momentum value and transition tag;
- rhythm profile and round mood tag;
- a stable digest for host-side verification.

Three rhythm profiles are available: `STANDARD`, `SYNCOPATED` and `RUBATO`. Mood tags are `BURST`, `DANCE`, `GRIND`, `FLURRY`, `CLIMAX`, `STALL`, `DESPERATION` and `MASTERY`. Context affects integer weights: slot position, previous action, opponent guard/attack state and actor health. The Park–Miller stream is seeded from the ordered tuple `(match_seed, round_index, arena_id, actor_id, opponent_id)`.

## Candidate contract

The host supplies a bounded candidate array from the actor's authored catalogue. The maximum is 32 entries and each candidate needs a unique non-zero ID and motif ID, an integer weight, an action category, a button command, a distance interval and the applicable frame-data values.

Candidates must be enabled and legal for the snapshot used to generate the phrase. Attacks additionally require readable telegraph, available counterplay and startup no shorter than the configured telegraph threshold. The candidate must remain within the distance interval. An empty or invalid pool ends generation with a typed status; no move is invented to fill a slot.

The director avoids the two most recently completed motif IDs when another legal option exists and avoids repeating the same exact candidate in adjacent beats when an alternative is legal. Repetition remains possible when a candidate is the only legal choice.

## Runtime use

1. At a fixed-tick boundary, obtain a `PotrebyDirectorContext` from the authoritative match with `potreby_round_director_context_from_match()`.
2. Set `actor_is_ai_controlled` only for an AI-owned fighter and report whether that fighter has pending player input. Do not point the director at a human-controlled fighter.
3. Build candidates from fighter data and current game-state legality. Call `potreby_round_director_generate()` once for the phrase.
4. Initialize a `PotrebyDirectorPlayback` with the AI fighter index and its next monotonic input sequence.
5. Call `potreby_round_director_playback_step()` before each 60 Hz simulation tick. It waits for the planned slot, rechecks the current candidate and current state, then submits the planned input via the existing `potreby_match_submit_input()` API. Repeated attack taps on the same button insert a sequenced release edge before the next tap; Guard and footwork remain held until the next authored command replaces them.
6. Run the normal combat tick. The combat runtime still owns startup/active/recovery, hitboxes, hit confirmation, damage, hitstop, collision, resources and round adjudication.

If player input is pending, the actor is human-controlled, the round ends, the plan belongs to another round, or the planned action becomes illegal, playback refuses or skips the beat. It never forces a move through recovery or changes the player's command stream. The host decides whether to generate a new phrase after an interruption.

## Determinism and replay

The generator uses only the stable match/round/arena/fighter tuple for its seed. Wall-clock time, render delta, camera state, audio callback order and network arrival order are not RNG inputs. All selection weights and timing values are integer-based. A plan digest is computed from explicit fields, not struct padding.

The existing `.rpl` v1 event format is unchanged. The director exposes a plan digest so a future host replay extension can record the plan and decisions; this increment does not claim that director decision events have already been added to `.rpl` v1.

## Presentation boundary

`mood`, `rhythm`, `accent`, `blend_frames`, `momentum_permille` and `transition` are presentation metadata. The host animation/camera/audio layer may use them for anticipation, follow-through, trails, restrained hit effects and smooth pose blending. It must not use camera or effect state to alter collision or hit confirmation. Approved frame-by-frame fighter artwork and final renderer presentation are not part of this native director increment.

## Verification

The dedicated C17 test covers deterministic plan identity, 3–8 beat bounds on an eight-slot grid, candidate filtering, duplicate IDs, anti-repeat history, player-input protection, live match binding, AI-only input dispatch, stale-plan rejection and 500 seeded soak cases. Reaper policy tests cover the matching ownership, phrase, telegraph, pool and mood constraints.

See the repository workflow `potreby-procedural-rounds.yml` for strict GCC/Clang and sanitizer checks.

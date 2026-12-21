# Potreby — Quasi-Random Round Director v1

**Status:** normative gameplay and simulation contract. The deterministic RNG and policy source are implemented; full combat integration remains pending.  
**Owner:** Ivan-VHS/DAK, under projects/potreby/.  
**Playable roster:** Ivan (ID 1) and Mora (ID 2) only.  
**Policy language:** Reaper.  
**Native implementation:** C17, bounded and host-callable.  
**Simulation:** DAK fixed-step game engine.  
**Presentation:** host-side renderer.

## 1. Design objective

Create cinematic, anime-paced exchanges without turning a fighting game into a dice roll. A round has a reproducible seed, legal move candidates and explicit counterplay. Randomness may vary which legal phrase is chosen; it may never decide whether an attack connects, invent a hitbox, erase recovery, grant damage or override player input.

The director is a scene composer, not a combat authority.

## 2. Two separate timelines

### Cinematic Phrase

A phrase is a sequence of 3–8 authored beats. A beat is a bounded action node such as entry, footwork, reposition, arena interaction, confirmed attack, accent or recovery. Not every beat is a damaging hit.

A generated phrase normally begins with 3–5 beats. An optional bonus tail may add 1–3 beats, but total length may never exceed 8. A phrase may abort early when interrupted, defended, invalidated by a state change or exhausted of legal follow-ups. It must never force an animation to fill empty slots.

A phrase contains at least one gameplay-relevant action. Camera cuts, particles, sound cues and decorative debris do not count as combat beats and cannot extend a phrase.

### Combat Combo

A combo is a separate, simulation-owned chain of hit-confirmed attacks. Its links are determined only by authored move data and current hitstun, juggle, cancel, recovery, distance and collision state. A feint, camera beat, prop animation or whiff cannot count as a confirmed combo link.

The phrase budget does not override combo legality. An eight-beat phrase may contain fewer than eight hits, and an actual combo may terminate before the phrase does.

## 3. Authority and determinism

1. Player input is authoritative for player-controlled fighters. The director never replaces, delays, edits or suppresses player commands.
2. The director may select an action only for a director-controlled fighter, and only from that fighter's authored move catalogue.
3. In local player-versus-player mode, the director may schedule eligible arena and presentation cues, but it may not choose either player's attacks or defense.
4. The simulation owns fixed ticks, collision, hit confirmation, resources, stage-object state, frame data and replay events.
5. The host renderer consumes immutable snapshots and presentation cues. It cannot write back into combat state.
6. Wall-clock time, render frame rate, camera state, audio callback order and network arrival order are forbidden RNG inputs.

The round seed is derived from the ordered tuple (match_seed, round_index, arena_id, fighter_a_id, fighter_b_id). Fighter IDs are nonzero and distinct; arena ID is nonzero. Match seed zero and round index zero are valid. Fighter order is stable for the match.

The RNG is Park–Miller with multiplier 48271 and modulus 2147483647. State is always in [1, 2147483646]. Seed normalization is seed modulo 2147483646, with zero normalized to one. All operations use integer arithmetic. Bounded selection uses rejection sampling, a maximum bound of 1,000,000 and a finite retry budget of 16.

The weighted pool accepts at most 32 candidates and a total weight no greater than 1,000,000. Zero weights are ignored. Empty, malformed or oversized pools are typed failures, not success-shaped defaults. A retry-limit failure must choose an authored safe-neutral fallback or end the phrase; it must not silently select an arbitrary candidate.

## 4. Candidate generation pipeline

The director filters before randomizing:

1. Read one stable simulation snapshot at a tick boundary.
2. Select the active fighter profile and authored move catalogue.
3. Filter by action ownership, state, startup/recovery, hitstun/cancel rules, distance, facing, height and real stage geometry.
4. Filter arena interactions by object existence, availability, range, integrity and per-phrase budget.
5. Reject actions whose startup is below the authored counterplay threshold or whose tell is obscured by a gameplay VFX layer.
6. Apply phrase length, bonus-tail and anti-repetition constraints.
7. Compute integer weights from authored base weight and bounded context factors.
8. Draw one candidate from the remaining pool using the round RNG.
9. Commit the chosen action only at the next legal simulation boundary.
10. Record seed, candidate IDs, weights, chosen ID, tick and rejection reasons in the replay log.

Zone, distance and resource multipliers use integer permille values from 0 to 1000. No floating-point probability or platform-dependent rounding enters the simulation. Candidate weights are clamped to the profile limit before entering the weighted picker.

If no candidate remains, select an authored safe-neutral fallback or end the phrase. Never relax collision, recovery, resource or telegraph rules just to keep the scene moving.

### Anti-repetition

Keep the last two completed phrase motif IDs in bounded history. Prefer candidates that do not repeat the most recent motif or the same environment interaction. A repeat is allowed only when it is the sole legal candidate. This is a deterministic preference, not a hidden difficulty adjustment.

## 5. Phrase anatomy and rhythm

| Beat group | Purpose | Legal examples |
|---|---|---|
| Entry | Establish intent | step-in, feint, short jab, low approach |
| Bridge | Change geometry | sidestep, roll, pivot, jump arc, authored wall rebound |
| Accent | Resolve an opening | confirmed strike, counter-hit, guard-break follow-up |
| Bonus tail | Extend a confirmed advantage | launcher, air follow-up, wall/edge conversion |
| Breath | Restore clarity | footwork reset, spacing beat, short recovery pose |

Only beat nodes marked compatible by move data may be reordered. Hitstun dependencies, startup/active/recovery phases, juggle rules and cancel windows are never reordered.

A completed phrase of six or more beats must contain at least one breath beat or equivalent low-impact spacing interval. This is a pacing requirement, not a forced pause during a punishable or active combat state.

## 6. Bonus Tail

A phrase may receive one bonus tail, containing 1–3 beats. It unlocks only when all of the following are true:

- the preceding hit is confirmed;
- the attacker has a legal cancel/follow-up window;
- a valid axis shift or edge/structure interaction actually occurred;
- the required meter/stamina is available and its normal cost is paid;
- every tail move exists in the current fighter's catalogue and passes all normal filters.

A block, whiff, camera angle, decorative impact or random roll alone cannot unlock the tail.

## 7. Lucky Break becomes an Opening Event

Opening Event is not a random critical hit. It may be marked only after a real counter-confirmation when the opponent is in positive recovery, the attacker is out of recovery, and distance is inside the authored follow-up range.

The next action must still pass ordinary timing, hitbox, resource and counterplay checks. Opening Event adds no damage, changes no hitbox and guarantees no follow-up hit. It changes the eligible candidate pool and exposes a short authored confirmation opportunity. A valid defender escape, block or interrupt remains available.

Both fighters receive a readable visual/audio cue. The event is recorded in replay and discarded if any precondition changes before commit.

## 8. Arena zones and finite objects

Zone tags bind to actual arena geometry; they do not create collision surfaces.

- **center:** neutral movement and standard 3–6 beat phrases.
- **structure:** authored wall/column rebounds, vertical routes and registered prop interactions.
- **edge:** displacement and tail conversions when geometry and resources permit.
- **dust:** presentation and visibility modifiers only.

Every wall, column, edge and prop must resolve to a collision shape or registered stage-object record.

A phrase may perform at most one physical prop interaction in v1. A prop must exist in the stage manifest, be available and be inside interaction range. Heavy objects have authored startup, range, recovery and readable trajectories. Light objects may provoke guard or movement but cannot create unavoidable hitstun. Decorative debris has no collision or damage. A broken object cannot be reused until stage simulation restores it.

## 9. Counterplay and visual clarity

Counterplay is a hard filter, not a weight. Candidate actions must have legal startup/recovery, authored minimum telegraph frames, visible fighter silhouettes and a valid defensive response wherever the move requires one.

Dust may soften background contrast and hide decorative fragments. It must never obscure silhouettes, active hit areas, startup tells, HUD resources or the next actionable direction. Gameplay-critical tells cannot be hidden by particles, shake, camera framing or impact flashes.

## 10. Camera, VFX and sound

Presentation events are deterministic outputs of simulation events, never simulation inputs.

- Dynamic zoom must preserve both fighters and the HUD safe area.
- Camera translation and shake are presentation-only; they cannot change world coordinates or collision.
- Camera cuts are prohibited during an active hitbox or unreadable startup window. Prefer a soft reframe at a phrase boundary.
- Shake is based on authored impact class, capped by the visual profile and never accumulated without a bound.
- Every phrase needs a deliberate breathing cue: spacing, a short audio gap, a dry object sound or a clean impact accent.
- Object sounds follow material tags from the stage manifest.
- Opening Events use one consistent audio/visual motif; pitch and volume cannot conceal a cue.
- Hit sparks, dust, impact flashes and camera effects occupy separate priority layers. Hit-confirm cues remain dominant over decorative debris.

## 11. Fighter data boundaries

Shared director code contains no hard-coded fighter-specific moves. Ivan and Mora each own a separate profile with stable ID, move catalogue, movement/attack/block/hitstun/recovery data, startup/active/recovery and cancel metadata, ranges, heights, costs, animation clips, frame events, hurtboxes/hitboxes and cue references.

The actual move inventory and character style must come from authored fighter data, not be inferred from names.

## 12. Reaper, DAK and host integration

Reaper owns portable director policy, phrase eligibility, candidate constraints and orchestration. DAK's existing fixed-step engine owns simulation time, input sequencing, state digest and render snapshots. The C17 layer provides only bounded native mechanisms that need a stable host-callable implementation. The renderer consumes snapshots and cues but cannot resolve attacks.

The director reads a stable snapshot and commits at tick boundaries. It does not read host clock, random-device state or renderer timing.

The native RNG and Reaper policy predicates are separate contracts in this initial slice. A production binding between the Reaper runtime and native RNG must be explicit and cross-runtime vector tested before being described as integrated.

## 13. Replay, debug and visual standard

Every replay header stores match seed, round index, arena ID, ordered fighter IDs, RNG algorithm version and profile version. Each director decision stores tick, candidate IDs, integer weights, selected candidate, filter reason codes, phrase slot and resulting simulation digest. Debug overlays may expose seed/state, candidate rejection reasons, phrase/combo state separately, startup/active/recovery/cancel windows, zone/object/resource state, Opening Event eligibility and replay digest. Overlays never change simulation state.

Potreby's 100-rule visual standard remains mandatory: shared proportions and pixel grid; indexed palettes and tested contrast; coherent arena lighting/shadows; deterministic animation/frame data; explicit VFX priority; readable HUD; separate Ivan/Mora data; debug overlays; reproducible atlas generation; and visual regression for neutral, hit, block, counter, wall and full-screen VFX states.

A seed may change selected authored actions and cue timing. It may not change fighter proportions, frame counts, palette indices, hitbox data or atlas layout.

## 14. Acceptance gates and implementation status

Acceptance requires deterministic seed/selection vectors, rejection of malformed RNG state and candidate pools, 3–8 phrase constraints, one bounded bonus tail, unchanged player input, presentation isolation from collision, valid Opening Event preconditions, only registered stage objects, deterministic replay and passing visual regression for approved display profiles.

Implemented in this initial slice: Park–Miller C17 RNG, ordered round-seed derivation, bounded unbiased draws, integer weighted picker, Reaper policy source and focused regression source.

Not yet implemented or verified: execution of the Reaper source in this environment, the production Reaper/native binding, full combat candidate pipeline, Ivan/Mora move catalogues, arena physics and stage objects, host presentation adapter, replay recorder and full visual regression. These remain explicit follow-on gates.

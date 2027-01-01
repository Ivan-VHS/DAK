# Potreby — one roster, fifteen fighters, forty shared combat systems

## Selectable roster

1. **Ivan** — rhythm counter-boxer / adaptive all-rounder. Signature: YELLOW LINE. Rhythm routes, stance changes, guard reads and measured comeback pressure; bonuses are capped.

2. **Mora** — phase trickster / parry control. Signature: VIOLET SHIFT. Phase movement, redirection, shield response and feint conversion; every evade has visible recovery.

3. **Kurt** — technical feint / precision rushdown. Signature: GLASS BREAK. Technical stance switches, offbeat strings and long-route scaling; low guard remains exposed.

4. **Vita** — armoured counter / defensive redirection. Signature: BLUE SENTINEL. Perfect guard, one bounded armour response and close shield reflection; no passive invulnerability.

5. **R-01** — mechanical zoner / rail interrupt. Signature: IRON PULSE. Rail-lane interrupts, pushback and defensive plating; slow movement creates a flank weakness.

6. **Blop** — power grappler / wall-splat bruiser. Signature: GOLD RUSH. Grapple pressure, wall-splat, armour breaks and critical-health power; throws remain readable.

7. **Shadow** — evasive assassin / concealed mix-up. Signature: VOID STEP. Concealed choices, micro-dash, low evade and fake-out pressure; evasions consume a limited resource.

8. **Skech** — trap controller / range disruptor. Signature: INK TRAP. Ink-vector lanes, low-profile strikes, rail interrupts and spacing traps; chase speed stays low.

9. **Vera** — just-guard specialist / counter tactician. Signature: CLEAN ANSWER. Perfect-guard windows, mirror counters and pattern reads; bonuses require precise timing.

10. **Leia** — agile angle-breaker / evasive striker. Signature: SIDEWIND. Sidewind approach, crosswind evade counters and aerial low-line movement; lower raw power limits trades.

11. **Marta** — combo technician / meter pressure. Signature: RED CIRCUIT. Resonance strings, rhythm priority and guard-pressure links; scaling prevents runaway damage.

12. **Nika** — mid-range whiff punisher / cold-read evasive. Signature: SILENT EDGE. Sidestep counters, first-low evade and precise range punishment; missed reads earn no bonus.

13. **Boris** — endurance tank / close-range breaker. Signature: LAST SIP. White-anchor mitigation, load-bearing guard and heavy punish routes; slow movement is the drawback.

14. **Max** — showman rushdown / trickster mix-up. Signature: PINK MIRAGE. Fake-outs, feints, phase mix-ups, offbeat chains and meter economy; fake-out conversion is limited.

15. **Shcherbaty** — counter thief / setup trap disruptor. Signature: LOST FRUIT. Row-ledger initiative theft, guard tax, pickpocket reflection and capped meter steal.

## Inheritance rule

The complete source and technique catalogue is in `data/arsenal.v1.json`. It contains forty documented technique systems. Every one of the fifteen playable fighters has all forty technique IDs in `technique_inheritance.techniques`, with a different mastery rating per fighter.

This is a shared combat toolbox, not a pairing system: no source fighter is converted to a separate playable slot; there are no partners, duos or paired-character definitions.

## Forty inherited technique systems

15 roster entries remain selectable. Full source descriptions are in the global catalogue. Techniques cover rhythm-link recovery, micro-dash, super-armour, range extension, just guard, priority inversion, hitstop/knockback, finishers, initiative reads, low-line evade, charged guard, concealed choice, shield reflection, rail interrupt, critical-health routes, pattern reads, sidewind mobility, combo/meter economy, anchor endurance, fake-outs, grappling, repositioning, traps, anti-guard pressure, phase shift and Row Ledger.

## Runtime contract

- `POTREBY_ROSTER_COUNT = 15` is the selectable fighter count.
- `POTREBY_FIGHTER_COUNT = 2` remains the number of simultaneous players in a match.
- `potreby_fighter_count()` and `potreby_fighter_at(index)` enumerate the fifteen stable roster entries.
- `potreby_fighter_find(id)` resolves only the playable roster; source-catalogue IDs are not new character slots.

## Verification and release boundary

JSON/schema and C17 tests verify the roster size, all-forty coverage, absence of pair fields, and parity between JSON and compiled C defaults. The present deterministic core executes each character's common light/heavy/special frame-data contract. The forty technique contributions are validated inheritance data; their individual passive effect dispatch still requires runtime implementation and balance qualification.

The current 14 named portraits and one procedural portrait remain visual references. Final move-timed full-body art and animation atlases are not marked complete.

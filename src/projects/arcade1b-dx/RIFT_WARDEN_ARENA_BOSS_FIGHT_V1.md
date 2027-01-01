# RIFT WARDEN — Arena Boss Fight v1

**Product:** DAK  
**Simulation:** shared deterministic C11 fusion core  
**Host:** native Qt 6 presentation  
**State ABI:** `DAK_FUSION_ABI_VERSION 2`  
**Qualification:** source-level vertical slice; platform and release gates remain open

## Encounter identity

RIFT WARDEN is a dedicated circular-arena boss fight. It is not a roster fighter, a wave-survival mode, or a repackaged Aether Relay run. The Warden is the single encounter focus. The player's one-button action controls a coupled orbital system: hold to build tether charge, release to change orbital velocity and radius, and tap on beat to phase-shift and create resonant protection.

The win condition remains six successful phase-locked counter-strikes before the player's hull is destroyed.

## Fight loop

1. Read the Warden's red arena telegraph and identify the attack lane.
2. Use tether release to reshape orbital radius and movement, or sustain a phase slip when the warning calls for it.
3. Survive the strike. A clean dodge leaves the Warden's core exposed for 60 simulation ticks.
4. During the opening, land a beat-window pulse while matching the Warden's current Solid/Echo phase and angular intercept.
5. Repeat as the Warden changes attack pattern at four and two remaining hit points.

A counter requires all four conditions: a live exposed-core window, a beat pulse, matching phase and a close orbital intercept. A pulse outside the opening cannot damage the boss.

## Boss stages

| Stage | Remaining Warden HP | Attack | Safe response |
|---|---:|---|---|
| 1 — Gravitic Sweep | 6–5 | Outer-lane sweep | Compress the orbit inward or leave the warned sector. |
| 2 — Rift Core Rupture | 4–3 | Inner-lane rupture | Expand the orbit outward or leave the warned sector. |
| 3 — Phase Hunt | 2–1 | Phase-aligned sector attack | Shift to the opposite phase, use the brief phase slip, or retain the resonant shield. |

Attack periods are 144, 120 and 96 fixed simulation ticks respectively. Every strike has a 24-tick warning. A stage transition starts a fresh warning cycle and never causes an immediate unannounced hit.

## Simulation invariants

- Authoritative time advances at 60 Hz, one tick per accepted step.
- Boss stage, attack kind, target angle, warning countdown, impact flash and exposed-core timer are part of deterministic state and the state digest.
- The host only presents these values; it does not schedule boss attacks or decide whether a hit lands.
- Warden attacks use the same world seed and tick identity as player simulation.
- A shield or phase slip suppresses a valid collision; the host cannot silently grant invulnerability.
- Hull damage resets the combo; a missed counter does not create boss damage.
- Six accepted counters end the fight in the won state. Zero hull ends it in the lost state.

## Input

- **Space / left mouse button:** press for a pulse, hold to build tether charge, release to slingshot.
- **P:** pause/resume.
- **R:** restart the encounter.

## Verification

The native core tests cover deterministic state digests, 24-tick telegraph countdown, each of the three lane/phase attacks, lane avoidance, stage escalation, exposed-core counter gating, wrong-phase rejection and ABI layout.

The following are still release gates, not inferred from source tests: Qt runtime packaging on supported hosts, real Illidia launch, screenshot regression, controller routing, target-hardware performance, accessibility review, crash recovery and an end-to-end playthrough at the intended difficulty.

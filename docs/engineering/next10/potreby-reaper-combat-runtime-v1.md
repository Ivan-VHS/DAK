# Potreby / Duck OS — NEXT-10 integration forecast

**Task:** `potreby-reaper-combat-runtime-v1`  
**Repository:** `Ivan-VHS/DAK`  
**Branch:** `feat/potreby-reaper-combat-runtime-v1`

## Known

- DAK has a bounded host/user-space C17 game engine with Q16.16 transforms and a fixed-step world clock.
- Reaper already validates DAK game-engine command streams.
- Mora application panels do not provide native process launching.
- Potreby is the single fighting-game identity; prior projects are migration sources.

## Inferred

- Combat should be a DAK domain module over the shared game world, not a second ECS.
- Reaper admission should reject invalid action intent before native resolution; C17 repeats bounds checks at its ABI boundary.
- Mora can safely expose discovery before a native session broker exists.

## Unknown

- The final process-session broker ABI and per-app consent UX.
- Which renderer/compositor, asset and audio backends will be qualified first.
- Whether the current CI workflow executes Reaper policy tests or only validates source shape.

## Ten stages

| # | Stage | Acceptance gate | Status |
|---:|---|---|---|
| 1 | Inspect DAK engine, Reaper policy and Mora ownership | Existing contracts mapped; no duplicate ECS or privilege path | Verified |
| 2 | Add Potreby C17 combat domain over DAK world | C17 build and CTest: roster, timing, guard, range, ticks, stale handles, rounds | Source added; CI pending |
| 3 | Add Reaper action/CPU policy | Invalid values fail closed; monotonic command stream delegates to shared policy | Source added; Reaper run pending |
| 4 | Register manifest and Mora discovery | Potreby appears in Games catalogue; native launch remains disabled | Source added; UI checks pending |
| 5 | Publish combat schema and migration policy | Versioned contracts and provenance boundary documented | Source added |
| 6 | Add native game-session service | Approved broker, consent, process identity, teardown and resource lease | Not started |
| 7 | Add renderer/compositor and asset streaming | Original fighters/arenas render through DAK-owned display contracts | Not started |
| 8 | Add input, audio, saves and replay | Bounded device adapters and deterministic replay proof | Not started |
| 9 | Produce original content and run combat QA | Human playtests, authored art/audio, accessibility and balance evidence | Not started |
| 10 | Qualify online and release | Session authority, abuse controls, transport tests and platform gates | Not started |

## Main risks

- A Mora card is not a native game launcher. Do not mark launch complete before an authorized broker exists.
- Potreby consumes the shared DAK world tick. Hosts must perform Reaper admission before advancing the world for a combat tick.
- Rendering, audio, gamepad, online, Steam and production assets must not be claimed without their actual implementations and evidence.
- Third-party assets/code require explicit licence and provenance review.

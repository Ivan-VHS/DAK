# Arcade1B DX — deterministic integration

## Scope and source boundaries

This is a separate DX/Arcade1B runtime module. It does not change the canonical Potreby project or its approved playable roster. Potreby remains the Ivan/Mora fighting game. The DX roster below is the historical 16-character Ponble 2.0 roster recovered from the workbook Ponble_Upgrade_Plan_2026.xlsx, tab Ростер_16_Персонажей, and the matching combat specification.

The workbook contains 48 implementation tasks and 16 fighters; it is not a 48-fighter roster. Only CH-01 through CH-16 are included here. The separate 22-entry recovered source variant is not used to expand this DX roster.

| ID | Fighter | HP 2.0 | Punch | Kick | Speed | Signature |
|---|---|---:|---:|---:|---:|---|
| CH-01 | Kaito | 1000 | 65 | 80 | 5 | PKP |
| CH-02 | Akira | 920 | 55 | 70 | 9 | PPKP |
| CH-03 | Valkor | 1150 | 85 | 85 | 3 | KKP |
| CH-04 | Seira | 960 | 50 | 95 | 6 | KGK |
| CH-05 | Ren | 1000 | 60 | 85 | 7 | GPK |
| CH-06 | Mira | 940 | 65 | 75 | 8 | KPGK |
| CH-07 | Drago | 1030 | 75 | 90 | 6 | KKK |
| CH-08 | Zero-9 | 1060 | 80 | 85 | 7 | PKPK |
| CH-09 | Chronos | 980 | 60 | 80 | 8 | GGPK |
| CH-10 | Kaguya | 930 | 55 | 85 | 9 | PKKP |
| CH-11 | Iron Hans | 1180 | 90 | 70 | 2 | PPGP |
| CH-12 | Nyx | 910 | 70 | 75 | 9 | PGPK |
| CH-13 | Aurelia | 1040 | 65 | 90 | 5 | GKPK |
| CH-14 | Vector-7 | 950 | 75 | 80 | 6 | PPKK |
| CH-15 | Ignis | 990 | 85 | 85 | 7 | KPKP |
| CH-16 | Oracle | 970 | 60 | 85 | 7 | GPGK |

The recovered workbook and combat specification do not contain the separate Pendulum Latch DX, Phase Shift DX, or Pulse Vault DX implementation files. Their mechanics in this module follow the explicit requirements supplied for this integration; thresholds absent from that brief remain profile-configurable rather than guessed.

## Native contract

- C11, fixed 60 Hz. Every FrameInput must have DtTicks == 1; wall-clock time is not read inside simulation.
- FrameInput contains PressedThisFrame, Held, DtTicks, and HoldDurationTicks.
- LoopModifiers contains Q16.16 speed/window scales and polarity, direction, and blind-pulse flags.
- GameStatus exposes phase, loop index, score, combo, fuel/timer, lockout, JUST shield, loop completion, and game-over state.
- Ten raw P/K/G actions are stored in a bounded, caller-owned queue and resolved in order, one per simulation tick.
- A seeded integer PRNG is part of state. The frame update does not call rand(), time(), use floating point, allocate, or access a global singleton.

## DX game mechanics

**Pendulum Latch DX.** A held latch brakes when the supplied hold duration is strictly greater than 220 ms. An on-beat press marks JUST, adds two to the Q16.16 multiplier, and refills the configured fuel amount. Loop B reverses direction; explicit direction and polarity modifiers remain composable.

**Phase Shift DX.** The action toggles between two layers. A toggle flagged near an obstacle emits the resonance shield. Holding the ghost meter burns it down when the profile ghost_burnout_ticks threshold is reached. The threshold is data-driven because the historical source did not specify a number.

**Pulse Vault DX.** On-beat action presses latch one of four locks. A missed beat clears the latch sequence and applies the configured lockout. The profile also supplies the anti-spam interval and lockout duration. Four valid latches complete the sequence; in Loop B they set Master Lock. Beat recognition is an input event supplied by the host, so render cadence cannot affect the simulation result.

BLIND_PULSE is a presentation modifier for the host and does not silently change gameplay state. regen_per_loop, lifesteal_permille, and fuel_refill_units are explicit profile fields.

## Legacy calibration profile

The default legacy profile records:
- 50 HP for each side;
- 1.35x as Q16.16 value 88474;
- light damage range 1–3;
- heavy damage range 3–10.

The profile exposes health regeneration and life-steal. Their exact old rates were not present in the recovered DX workbook/combat spec, so the default helper leaves both rates at zero; callers must supply the verified historical values before enabling them. No rate is fabricated.

## Snapshot, rollback, and ABI

- Snapshot is a fixed POD payload (244 bytes) containing the full 228-byte state, version, magic, and CRC32. A separate seeded-independent XXHash64 state digest is available for long replay comparisons.
- Capture/restore is allocation-free. Restore verifies magic, version, exact size, CRC32, ABI fields, profile bounds, and queue invariants before mutating live state.
- The C test covers snapshot round-trip, CRC corruption rejection, CRC32/XXHash64 parity, corrected-input replay from T, fixed-step rejection, and input-delay sweeps at 0/1/2/4 ticks across LoopA/Fever/LoopB.
- C compile-time assertions verify sizes and offsets. The .NET 9 contract independently checks the same layout using StructLayout.Sequential with Pack = 4.

## C# host and reporting

The .NET 9 contract defines matching phase/input/modifier/status/profile/state/snapshot structures and Cdecl declarations for native step and snapshot functions. Run reports carry both Author and TaskId; RunReportWriter.WriteAtomic writes via a temporary file and atomic replace.

## Verification boundaries

The workflow builds and runs the native tests on Windows, Linux, and macOS, and runs the managed ABI gate on .NET 9. The Linux native job enables ASan/UBSan. This proves compilation, layout, local deterministic replay, and the specified state-machine behavior. It does not claim online transport, server matchmaking, frame-perfect renderer integration, a completed 16×16 competitive balance study, or release packaging for every OS.

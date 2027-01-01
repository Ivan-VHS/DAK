# RIFT WARDEN — Medieval Arena Boss Fight v1

**Product:** DAK  
**Genre:** medieval fantasy, melee arena boss fight  
**Simulation:** independent deterministic C11 combat core  
**Presentation:** native Qt 6 arena host  
**Qualification:** source-level vertical slice; release gates remain open

## Identity and tone

RIFT WARDEN is a one-on-one medieval fantasy boss fight in a sealed old-stone arena. The player is a mortal fighter facing a legendary armoured Warden. Combat is built around cold steel, weight, distance, stamina, readable attack commitment and earned counterattacks.

The tonal references are Fable's storybook adventure, the user's «Драк» reference, and the humane, wry, absurdist flavour of Pratchett-like fantasy. Use these as broad tonal coordinates only: create original characters, creatures, lore, dialogue, symbols and plot.

No orbital movement, tether-charge mechanics, space combat, phase pulses, resonance shields or science-fiction boss systems belong to this game.

## Core combat loop

1. Read the Warden's stance and attack telegraph.
2. Decide whether to roll clear, hold guard or risk a timed parry.
3. Close distance and manage stamina; a weapon committed to a swing has startup and recovery.
4. Strike from the correct facing and range. Light attacks are quicker; heavy attacks cost more stamina and deal greater damage and posture pressure.
5. Build posture damage, stagger the Warden, and punish the recovery window.
6. Survive the escalating fight and defeat the Warden.

Taking a hit never grants a free counter window. A clean dodge or successful parry can expose the boss; a block mitigates damage but still costs stamina. An exhausted guard can break.

## Weapons

| Weapon | Combat identity |
|---|---|
| Longsword | Balanced reach, stamina cost and recovery. |
| War axe | Heavy impact and posture damage at a higher stamina cost. |
| Mace | Strong armour/posture pressure, shorter range and slower recovery. |
| Spear | Longest reach; rewards distance management and accurate facing. |

Weapons use independent profiles for light/heavy range, damage, stamina cost, wind-up, recovery and posture pressure. A weapon cannot be swapped in the middle of an attack animation.

## Warden phases

| Stage | Boss health | Behaviour |
|---|---:|---|
| Gatekeeper | 1200–801 | Slashes, overhead cleaves and deliberate thrusts; longer warnings. |
| Ashen Knight | 800–401 | Faster advance and shorter warnings; adds the broad sweep. |
| Riftbound | 400–1 | Shortest warning and recovery cadence; all attack forms remain available. |

Boss attacks have deterministic warning, active and recovery windows. The C11 simulation decides hit outcomes; the Qt host only renders the fight state.

## Controls

- **WASD:** move and set facing.
- **J:** light attack.
- **K:** heavy attack.
- **L (hold):** guard.
- **I:** timed parry.
- **Space:** evasive roll.
- **1–4:** longsword, war axe, mace, spear.
- **P / R:** pause / restart.

## Determinism and verification

The simulation advances at 60 Hz in fixed single-tick steps. Player and boss positions use Q16.16 fixed point. Seeded attack choice, timers, stamina, posture, hit resolution and outcome are part of the state digest.

The new regression suite covers deterministic replay, weapon profiles, attack lockout, parry/counter, block mitigation, dodge evasion, telegraph countdown, three-stage escalation and invalid-input rejection.

Release qualification still requires successful CTest on supported platforms, Qt packaging, controller routing, screenshot regression, actual Illidia launch, target-hardware performance, accessibility review and a complete playthrough at the intended difficulty.

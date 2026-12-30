# Potreby Training Lab policy v1

**Source:** \`policy/training_policy.rpr\`  
**Profile:** \`potreby.training-session.v1\`  
**Status:** offline policy contract; native Training Lab UI remains a separate integration task

## Scope

The policy defines a local Training Lab setup using the existing offline profile:

- one local human and one local dummy;
- exactly two active fighter slots and the canonical fifteen-fighter registry;
- a fixed 60 Hz simulation step;
- dummy behavior: idle, guard, crouch-guard, jump or locally recorded-input playback;
- reset behavior: manual, after hit, after block or round start;
- normal, infinite or recover-on-hit health; normal or infinite meter;
- frame-step, bounded local input recording and a controlled recording-slot count;
- bounded scheduler cadence, damage scaling and dummy guard delay.

The training scheduler may change how often the host requests a fixed simulation tick. It must not change the simulation's fixed 1/60-second delta or feed render interpolation back into combat state.

## Recording limits

Training recordings reuse the offline replay event ceiling of 262,144 events. Recording is either disabled with zero slots/zero event budget, or enabled with one to four slots and a positive event budget within that ceiling. A dummy cannot use recorded-input playback unless local recording is enabled.

## Verification

The RPR fixture checks valid default and recorded-dummy profiles, then rejects unsupported fighters, modes, invalid flags, out-of-range cadence, damage scaling, guard delay and over-budget recordings. The Potreby workflow executes the fixture through both Reaper reference Tree-walk and VM engines.

## Ownership

This contract validates settings and local intent. It does not implement the Training Lab UI, dummy controller, input recorder storage, renderer or simulation. The C17 runtime remains authoritative for combat state, and the host remains responsible for the local training controls. No network, server, matchmaking or remote-control path is admitted.

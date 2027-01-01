# Illidia built-in games

## TRI//SHIFT

**One game. Three equal mechanics. One simultaneous pulse.**

TRI//SHIFT is one fused survival arena in which Orbit, Overdrive and Circus remain active together on every 120-tick gate (2 seconds at 60 Hz). One rising-edge PULSE fires radially, shifts the racer one lane and reverses the acrobat's gravity.

The three hazard systems are evaluated independently at each shared gate. Clean systems contribute to a shared score and combo; a missed system resets the combo and costs one shared life, with at most one life lost per checkpoint. Every fifth gate contains a three-hit orbital boss. Clean road gates charge nitro; perfect tri-system gates grant a shared shield.

The native Qt host, local best-score persistence and built-in launch route remain distinct from the Reaper rules contract.

## Rift Warden

**An orbital boss duel built around timing, phase and resonance.**

Rift Warden is authored in Reaper source at \`rift_warden.rpr\`. The player is anchored while the Warden follows an eight-point Q16.16 orbit. A 60 Hz deterministic simulation combines tether charging, Solid/Echo phase shifting, a rhythm-based parry window and the Pulse Vault finisher.

- Perfect parry: 0–110 ms; normal: 111–240 ms; late: 241–360 ms.
- The Warden attacks on a 45-tick cadence and exposes its core during ticks 20–39 of each 60-tick phase window.
- Player and Warden must occupy the same phase layer for Pulse Vault damage.
- Boss phases transition at 75%, 40% and 15% health.
- Victory requires six confirmed phase-accurate strikes.

The canonical Reaper acceptance fixture is \`tests/rift_warden_game.rpr\`; its declarative package manifest is \`config/games/rift-warden/manifest.v1.json\`.

The current DAK runtime provides only a partial user-space game-engine slice and render-plan contract. Rift Warden's Reaper rules and host command envelope are authored, but native presentation, asset integration, Reaper VM execution and device qualification are still pending. **The catalog entry remains non-launchable until these release gates pass.**

## Source ownership

- Reaper: gameplay rules, state validation and deterministic policy.
- DAK: host runtime, entity lifecycle, input delivery, window/surface and launch integration.
- VentuSample: audio production, mixing and endpoint execution.
- HopeYouRise: reusable game-engine runtime; consumed through explicit bridge contracts only.

No new C/C++, JavaScript, Python, shader or other non-Reaper gameplay source is introduced by the Rift Warden rules slice.
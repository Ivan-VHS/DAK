# Potreby — cinematic chaos round v1

## Round behavior

A seeded scene director starts with the first simulation tick and schedules continuous short action chains. Each chain contains **3–8 beats**, with a small bounded pause between beats. Ivan and Mora alternate as the scene actor so neither fighter becomes a permanently scripted spectator.

The director mixes dashes, vaults, slides, side switches, arena-zone rebounds, thrown stage props, lucky strikes and two-hit linked follow-up bursts. Every chain contains a movement beat, a linked strike and a prop interaction. Longer chains add a lucky strike and a zone rebound; remaining beats are selected from the complete action set.

Lucky strikes have a deterministic chance to connect. A successful scene strike still uses the same fighter health, guard, stamina, hitstun and combo accounting as ordinary combat. Combo credit is capped at eight links. Props have fixed identities, bounded lifetimes and cooldowns; they cannot create unbounded entities or allocate memory during a round.

## Determinism

The scene seed is stored in `PotrebyMatch`. Use `potreby_match_init_seeded` to provide an explicit replay seed. The default initializer derives a stable seed from the world generation, fighter handles and fighter IDs. The PRNG, action selection, collision checks and all positions use integer arithmetic on the fixed 60 Hz simulation tick. Re-running the same seed and input stream reproduces the same scene-event stream and transforms.

## Host rendering contract

The simulation does not draw pixels or perform device I/O. Each tick exposes up to eight `PotrebySceneEvent` cues, including tick, actor, target, chain index, coordinates, damage and flags. Overflow is counted rather than growing an unbounded queue. The match also exposes two bounded prop states for host-side rendering. Fighter movement is written back to the shared DAK world, so the normal render snapshot remains the authoritative fighter transform source.

A host renderer can map cues to anticipation, hitstop, trails, wall-bounce, dust, prop trajectories, hit flashes and bounded camera motion. It must preserve fighter readability, never obscure a fighter for more than three frames, and respect reduced-flash/reduced-shake settings from the Potreby visual standard.

## Limits

This change adds the deterministic scene director, prop state and render cues. It does not claim a completed production game window, final sprite atlases, stage art, sound-device backend, replay storage, controller mapping or online play. Those remain separate host/product integration gates.

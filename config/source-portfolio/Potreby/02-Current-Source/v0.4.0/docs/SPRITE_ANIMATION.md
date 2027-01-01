# Potreby — 29-fighter motion and sprite integration

## 2027 roster binding

The native game contains 29 named fighters in fixed slot order:

| Slot | Display name | Legacy name |
|---:|---|---|
| 1 | VAYN | Ivan |
| 2 | MORVA | Mora |
| 3 | KAIRO | Kurt |
| 4 | VYRA | Vita |
| 5 | RUNE | R-01 |
| 6 | BRIX | Blop |
| 7 | SHADE | Shadow |
| 8 | KREO | Skech |
| 9 | VEXA | Vera |
| 10 | LYRA | Leia |
| 11 | MARZ | Marta |
| 12 | NYX | Nika |
| 13 | BORO | Boris |
| 14 | MAKO | Max |
| 15 | GRIP | SAMBO |
| 16 | DUKA | UTKA |
| 17 | KLO | KLOZ |
| 18 | ILIX | ILLIDIA |
| 19 | HELIX | HELLDUCK |
| 20 | BRUT | BLOB |
| 21 | VANTA | REAPER |
| 22 | NULL | NUN |
| 23 | SAINT | SAINTSI |
| 24 | FRAY | FRAGILE |
| 25 | LUX | LUCI |
| 26 | KLYRA | KLIPOT |
| 27 | TORQ | TOOLNG |
| 28 | RIOT | REAPERCRIPPLE |
| 29 | OXIDE | OPLAGUE |
| 30 | RESERVED | — |

Blop and BLOB are distinct identities (BRIX and BRUT). Fighter IDs, slots and atlas coordinates remain stable.

## Native frame-driven motion runtime

The active C++20/X11 game now builds `source/fighter_motion.cpp` into the live executable. It generates deterministic per-frame skeletal poses for all 29 named fighters using an individual motion profile per fighter, then draws the animated limb chains through the native renderer.

- 29 named fighter profiles, kept in slot order.
- 33 motion clips per fighter, 957 declared clip tracks in total.
- 4–16 sampled frames per clip at a nominal 12 pose samples per second.
- Fixed-step combat remains 60 Hz; attacks sample their animation frame from the authoritative attack elapsed/total tick count.
- Walk/run/dash, crouch, jump, backstep, guard/parry, combos, special/ultimate, hit reaction, fall, get-up, defeat and social poses are available as frame tracks.
- Every frame is sampled deterministically from fighter ID, clip, frame index and facing direction; no random pose changes occur during replay.

The manifest at `assets/fighters/production-motion-library.v1.json` describes every fighter, profile and clip. `tools/validate_motion_library.py` checks its roster binding, clip completeness, frame counts and side-specific attack contract.

## Separate right/left attacks

The combat state carries both the action and the anatomical attacking side:

| Input class | First strike | Next strike |
|---|---|---|
| Hand | Right hand | Left hand |
| Foot | Right leg | Left leg |

Hand and leg alternators are independent. A hand punch does not advance the kick-side state. The renderer selects one of four distinct clips: `punch_right_hand`, `punch_left_hand`, `kick_right_leg` or `kick_left_leg`. Combo clips remain multi-beat sequences and do not erase the side state from the underlying attack events.

Facing is applied as a horizontal transform to the sampled local pose. The selected anatomical limb remains the same limb when the fighter turns to face the opposite side; it is not relabelled as the other arm or leg.

## Current visual asset status — do not conflate rig clips with raster sprite sheets

The current source still contains two raster reference resources:

| Slots | Available raster art | Runtime role |
|---|---|---|
| 1–14 | Existing 256×256 portrait atlas (64×64 tiles) | Character select / archive portrait |
| 15–29 | Transparent 640×384 combat pose atlas (5×3 cells, 128×128 each) | One reference pose per added fighter |
| 30 | No fighter | Reserved |

The 33 clips per fighter are currently **runtime-generated skeletal/vector frame tracks**, not 33 sets of artist-authored PNG frames. The live fight renderer uses those sampled poses for movement and limb motion. The atlas library shows the reference art, clip contract and mirror preview. This work does not create or claim final RGBA sprite sheets, hand-painted texture details, or frame-by-frame raster cleanup for every character.

That distinction is deliberate: no duplicated placeholder cells, baked checkerboard transparency, or single mirrored punch relabelled as a different anatomical attack are used to inflate the raster asset count.

## Production RGBA sheet acceptance gate

When authored sprite sheets are supplied or generated, they must not replace the live rig clips until they pass all checks:

1. Stable identity, anatomy, body proportions, costume, palette and silhouette across the entire sequence.
2. Explicit clip ID, frame order, frame timing and loop boundary.
3. Four distinct attack sequences: right hand, left hand, right leg and left leg.
4. Separate facing-left and facing-right validation, including asymmetrical costume elements.
5. Shared baseline, pivot, canvas bounds, contact pose and collision reference.
6. True RGBA transparency, clean anti-aliased alpha edges, no background pixels, halos or clipped limbs.
7. Plausible weight transfer, balance, joint range, planted-foot behavior and smooth adjacent-frame motion.
8. Automated bounds, empty-frame, duplicate-frame, alpha and timing checks plus in-game review.

## Build and tests

From the repository root:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/bin/potreby --self-test

The motion suite validates 29 profiles, all 33 frame tracks per fighter, deterministic sampling, safe joint bounds, facing mirroring, and the four independent anatomical attack clips. The procedural combat suite also checks independent left/right alternation for hands and legs. The manifest test confirms all 957 clip declarations remain bound to the 29-fighter roster.

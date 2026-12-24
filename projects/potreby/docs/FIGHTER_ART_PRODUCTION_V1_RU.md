# Potreby — production fighter art bible v1

## Scope and identity

This profile locks the visual direction for the existing 15-fighter gameplay roster without changing combat IDs, roster names, voice keys, balance values or replay determinism. The submitted concept roster is used as an art-direction reference in row-major order; its labels are stored as visual aliases only.

Canonical gameplay identity remains the ID in `data/fighters.v1.json`. The concept-reference mapping is:

| # | Gameplay ID | Gameplay name | Visual reference alias | Silhouette / combat read |
|---:|---|---|---|---|
| 01 | `ivan` | Ivan | SAMBO | compact sambo striker, blue / white / red |
| 02 | `mora` | Mora | UTKA | agile beret fighter, gold / black |
| 03 | `kurt` | Kurt | KLOZ | slim technical counter, copper / cream |
| 04 | `vita` | Vita | ILLIDIA | quick technical fighter, blue / white |
| 05 | `r01` | R-01 | HELDDUCK | articulated industrial machine, silver / amber |
| 06 | `blop` | Blop | BLOB | heavyweight brawler, orange / charcoal |
| 07 | `shadow` | Shadow | REAPER | low-profile hooded rushdown, violet / black |
| 08 | `skech` | Skech | NUN | cloaked counter tactician, slate / ivory |
| 09 | `vera` | Vera | SAINTSI | precise counter fighter, forest / gold |
| 10 | `leya` | Leya | FRAGILE | high-tempo striker, amber / rose |
| 11 | `marta` | Marta | LUCI | gadget-assisted zone control, teal / coral |
| 12 | `nika` | Nika | KLIPOT | evasive striker, violet / lilac |
| 13 | `boris` | Boris | TOOLNG | heavy tank, ivory / bronze |
| 14 | `max` | Max | REAPERCRIPPLE | showman brawler, magenta / black |
| 15 | `shcherbaty` | Shcherbaty | OPLAGUE | rugged pressure fighter, deep green / amber |

The machine-readable source of truth for palettes, body-build notes, attack identity, VFX colors and animation budgets is `data/fighter-presentation.v1.json`.

## Per-character attack language

Every fighter has an individual signature move and a different motion grammar; a recolor of another fighter's pose set is not an acceptable substitute.

| Fighter | Main attack language | Signature move | Signature effect |
|---|---|---|---|
| Ivan | jab-cross, body hook, sambo throw | Sambo Break | blue impact arc with red streak |
| Mora | feint, step-through cross, crescent kick | Gold Step | thin golden crescent and afterimages |
| Kurt | straight-line jab, elbow counter, intercept kick | Precision Overload | copper angular shock lines |
| Vita | palm check, pivoting backfist, rising kick | Blue Comet | cyan comet arc |
| R-01 | servo jab, hydraulic hammer, powered kick | Overdrive Cannon | amber pressure cone and exhaust flare |
| Blop | body punch, double-fist smash, crushing kick | Groundbreaker Slam | orange ground ring and dust |
| Shadow | low flurry, rising hook, sweep-to-heel | Void Edge | violet crescent and dark afterimage |
| Skech | parry jab, elbow counter, intercept knee | Null Counter | monochrome radial snap |
| Vera | measured palm, backfist counter, side kick | Stillwater Reversal | green ripple with gold contact flash |
| Leya | alternating jabs, step-in cross, double roundhouse | Amber Tempo | amber trails with rose impact spark |
| Marta | emitter jab, forearm strike, checking kick | Spark Net | cyan lattice and coral sparks |
| Nika | feint jab, turning palm, hook kick | Violet Slip | violet spiral ribbon |
| Boris | guarded body punch, shoulder check, stamping kick | Iron Gate | bronze impact ring and dust plume |
| Max | rhythmic jab, wide hook, turning heel | Showstopper Barrage | magenta ribbon crescents |
| Shcherbaty | overhand-elbow chain, shoulder rush, shin kick | Ragged Maul | acid-green slash with amber grit |

## Anatomy and pose continuity

The style is hand-authored arcade pixel art, not anatomical photorealism. “Realistic constitution” means the stylized body still obeys believable human construction, weight, articulation and contact:

1. Each character owns one stable rig. Keep head, neck, shoulders, elbows, wrists, pelvis, knees, ankles and feet attached in the same relative proportions throughout all clips.
2. Human fighters should read within a stylized 6.5–7.5-head height range. Build and proportions remain character-specific: compact, lean, tall, muscular and heavyweight shapes must not collapse into one generic body.
3. R-01 is the sole mechanical rig. Its hinge centers, segment lengths and armor attachments stay fixed; do not animate armor by stretching the limb underneath.
4. A grounded stance must carry weight through a plausible support foot and center of mass. Jump and fall clips may leave the floor only when the action calls for it.
5. Punches and kicks show a readable kinetic chain: foot pressure → hip rotation → torso rotation → shoulder/elbow or hip/knee extension → follow-through → recovery.
6. No duplicated, missing, fused or rubber-stretched limbs; no floating hands/feet; no inconsistent left/right limb identity; no impossible knee or elbow reversals.
7. Hair, cap, hood, coat tails, belts, goggles and armor plates are secondary motion attached to stable landmarks. They may lag; they may not detach, teleport or hide contact frames.
8. Hitboxes, hurtboxes and pushboxes remain separate gameplay data. Pixel silhouette and transparent padding never define combat geometry.
9. VFX are separate layers. They may reinforce impact but must not hide the striking limb, contact point, fighter silhouette or startup/active/recovery read.

## Atlas format and animation budget

The locked authoring target is encoded in the JSON profile:

- 128×128 logical frame cells; 1024×1024 atlas pages; 8×8 cells per page.
- 104 authored frames per fighter across 15 clips; 1,560 frames for the 15-fighter roster.
- Two pages per fighter (64 slots per page; the second page is partially filled).
- Straight RGBA8 with a real transparent alpha channel; 2–4 px padding; feet-center pivot.
- 16–32 colors per fighter; nearest-neighbor sampling; source faces right and is mirrored for player two.
- 60 Hz logic. Presentation clips follow combat events but never change simulation timing or combat state.

Clip budget per fighter:

| Clip | Frames | Loop |
|---|---:|---|
| Idle | 6 | yes |
| Walk | 8 | yes |
| Light punch | 6 | no |
| Heavy punch | 8 | no |
| Light kick | 6 | no |
| Heavy kick | 8 | no |
| Block | 4 | yes |
| Light hit reaction | 4 | no |
| Heavy hit reaction | 6 | no |
| Fall / knockdown | 8 | no |
| Get up | 6 | no |
| Signature special | 12 | no |
| Win | 8 | no |
| Lose | 6 | no |
| Taunt | 8 | no |
| **Total** | **104** | |

Frame events may mark anticipation, active contact, impact, follow-through and recovery. Actual startup/active/recovery values remain in the canonical fighter combat data.

## Quality gate

A future raster atlas is not accepted until it passes:

- exact roster ID and clip coverage;
- uniform cell dimensions, stable feet-center pivot and transparent alpha;
- no checkerboard pixels, matte fringe, alpha halo, UV bleed or palette contamination;
- no frame-to-frame limb, costume or accessory discontinuity;
- no impossible joint construction or unsupported body weight;
- unique primary and VFX colors across the roster;
- distinct special-move silhouette and effect treatment per fighter;
- nearest-neighbor pixel sampling and visual regression at native scale;
- a review of hitbox/hurtbox overlays separate from art;
- package inclusion and a native HopeYouRise renderer smoke test.

## Delivery status

This change pins the complete 15-fighter visual direction and the machine-readable authoring contract. It does **not** claim that all 1,560 raster frames have been drawn or that the production atlases have been imported into the renderer. The existing asset manifest continues to report missing raster art honestly until approved PNG pages and animation clips are actually committed and validated. The renderer/clip API and this presentation contract are compatible, but asset import, per-character clip binding and golden-frame review remain release gates.

Run the focused contract test from the DAK repository root:

```sh
python3 projects/potreby/tests/test_fighter_presentation.py
```

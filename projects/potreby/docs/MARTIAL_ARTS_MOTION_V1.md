# Potreby — Martial Arts and Motion System v1

## Scope

This increment maps the supplied 100 martial-arts entries onto Potreby's existing canonical 15-fighter roster. Every entry is assigned exactly once; five fighters receive six influences and ten receive seven. The mapping is game-design metadata, not real-world training instruction.

The versioned source of truth is data/martial-arts-motion.v1.json. Its schema is schemas/martial-arts-motion.v1.schema.json. Run python3 tests/validate_martial_arts_motion.py to check roster identity, coverage, uniqueness, fighter counts and frame budgets.

## Distribution

| Fighter | Disciplines | Count | Movement identity |
|---|---|---:|---|
| Ivan | 1, 2, 22, 62, 90, 92, 97 | 7 | Shotokan/boxing line fighter; compact guard, straight entries, short counter-combos. |
| Mora | 5, 25, 27, 30, 56, 63, 86 | 7 | Evasive kick-and-flow fighter; spring steps, spinning kicks, angle changes. |
| Kurt | 4, 21, 33, 34, 42, 43, 44 | 7 | Close-range hand trapper; center-line chains, short redirects, palm finishes. |
| Vita | 6, 28, 35, 36, 37, 45, 46 | 7 | Circular internal-style counter fighter; weight shifts, pivots, soft-to-hard reversals. |
| R-01 | 23, 24, 47, 50, 51, 55 | 6 | Armoured hybrid; mechanical guard, clinch pressure, powered knee and baton-like feints. |
| Blop | 16, 31, 41, 60, 66, 77, 81 | 7 | Heavy grappler; low base, forward pressure, sumo-style pushes and wrestling throws. |
| Shadow | 17, 54, 58, 83, 84, 87, 88 | 7 | Evasive ambusher; low stance, diagonal entries, slip-and-sweep transitions. |
| Skech | 8, 9, 67, 68, 69, 93 | 6 | Counter grappler; redirection, grip changes, controlled throws and positional control. |
| Vera | 10, 11, 12, 65, 95, 96 | 6 | Precision duelist; measured distance, parries, linear lunges and clean recovery. |
| Leya | 13, 14, 18, 19, 20, 49 | 6 | Long-weapon specialist; staff arcs, pivots, range checks and sweeping movement. |
| Marta | 26, 29, 32, 38, 39, 40, 52 | 7 | Combination striker; hand-leg strings, level changes and throw-ending routes. |
| Nika | 15, 57, 61, 64, 73, 74 | 6 | Long-range evasive mover; deliberate setup, diagonal retreat and sharp kick counters. |
| Boris | 70, 71, 72, 76, 78, 79, 80 | 7 | Endurance grappler; strong base, clinch entries, belt-wrestling throws and balance work. |
| Max | 7, 59, 82, 94, 98, 99, 100 | 7 | Showman bruiser; feints, heavy contact, grappling finishes and rhythmic stick-fighting flourishes. |
| Shcherbaty | 3, 48, 53, 75, 85, 89, 91 | 7 | Unorthodox hybrid; broken rhythm, level changes, close-range pressure and ground transitions. |

## Movement grammar

Each fighter has a distinct stance, footwork model, rhythm, preferred range, defensive answer, three mapped attacks and a signature combo. The input contract remains unchanged:

- Light maps to the short, fast expression of the fighter's primary disciplines.
- Heavy maps to the fighter's most forceful or range-controlling expression.
- Special maps to the signature multi-beat movement.
- Guard and evade/counter follow the movement profile rather than changing the combat resolver.

The animation plan targets 60 Hz presentation and bounded clips: idle 8 frames, walk 8, dash 6, light 15, heavy 15, special 20, guard 8, hit 5, knockdown/recovery 8, and victory/defeat 12. These are authoring targets, not evidence that those frames have already been painted or packed.

## Runtime boundary

The native Qt host loads this profile as a read-only presentation resource and shows each fighter's style badge and signature-move name on the select/HUD surfaces. Potreby's C17 combat resolver remains authoritative for hit confirmation, damage, timing and recovery; the style profile does not override those contracts.

The HopeYouRise presentation API accepts caller-owned ARGB8888 atlases and validated frame clips. Production animation integration still requires approved per-fighter atlases, frame rectangles, feet-center pivots, transparent backgrounds, facing validation and screenshot regression. The generated first-six concept strip is a visual reference only; it is not promoted to production frame data. Remaining source art and all production action clips are still release gates.

## Art direction and review

Preserve the existing character identities and visual cues. Use detailed pixel-art full-body characters with clear anatomy, readable silhouettes, intentional costume materials and transparent backgrounds. Do not use colored rectangles, stick figures, generic silhouettes or unrelated replacement fighters. Each production fighter atlas must be authored and reviewed independently before its manifest status changes from pending.

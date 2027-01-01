# Potreby — Character Naming 2027

**Status:** canonical display-name decision record  
**Scope:** fighter names only. The game title remains **Potreby**.

The selected names are short, distinctive, easy to pronounce, and readable in a compact fighting-game roster. They are intended to work in character select, match HUDs, voice callouts, tournament brackets, and community discussion.

## Canonical naming decisions

| Stable ID | Previous display name | Option A | Option B | Option C | Selected | Rationale |
|---|---|---|---|---|---|---|
| `ivan` | Ivan | Kade | Axel | Jax | **Kade** | Compact lead name for a balanced street fighter. |
| `mora` | Mora | Nyra | Vira | Sora | **Nyra** | Fluid, distinctive cadence for an agile trickster. |
| `kurt` | Kurt | Blaise | Rook | Dax | **Blaise** | Sharp, high-impact callout for a power striker. |
| `vita` | Vita | Vexa | Aegis | Vira | **Vexa** | Fast, technical and memorable. |
| `r01` | R-01 | Axiom | Bastion | Unit-9 | **Axiom** | Gives the machine a character name while preserving its model ID. |
| `blop` | Blop | Bront | Grit | Knox | **Bront** | Heavy consonants fit a heavyweight brawler. |
| `shadow` | Shadow | Nox | Vanta | Shade | **Nox** | Minimal, dark and instantly readable. |
| `skech` | Skech | Cipher | Trace | Scribe | **Cipher** | Fits a tactical fighter who reads patterns. |
| `vera` | Vera | Sable | Veyra | Arden | **Sable** | Clean, controlled sound for a precision counter fighter. |
| `leya` | Leya | Lynx | Lira | Zephy | **Lynx** | Agile, angular and easy to call out. |
| `marta` | Marta | Rhea | Taryn | Vala | **Rhea** | Strong, direct name for a zone-control specialist. |
| `nika` | Nika | Kestrel | Kira | Nyx | **Kestrel** | Suggests quick movement and precise interception. |
| `boris` | Boris | Grom | Draven | Vargo | **Grom** | Weighty, concise name for an endurance bruiser. |
| `max` | Max | Jett | Juno | Riven | **Jett** | Energetic stage-name quality for a showman. |
| `shcherbaty` | Shcherbaty | Rask | Klynt | Vorn | **Rask** | Hard-edged identity without a descriptive label. |
| `kairo` | Kairo | Aren | Kairox | Sair | **Aren** | Clear, versatile name for a stance-switch technician. |
| `suri` | Suri | Sena | Yara | Luma | **Sena** | Calm, precise cadence for a redirection defender. |
| `riff` | Riff | Koda | Juno | Riven | **Koda** | Rhythmic, punchy name for a tempo-chain fighter. |
| `brakka` | Brakka | Vargo | Kael | Drog | **Vargo** | Grounded, strong sound for a close-range grappler. |
| `masterro` | Master Ro | Renzo | Rozen | Enso | **Renzo** | Mature martial-arts presence without a rank prefix. |
| `vesper` | Vesper | Veyl | Noira | Onyx | **Veyl** | Sleek, elusive name for an evasive counter fighter. |
| `riot` | Riot | Glitch | Ruckus | Vexel | **Glitch** | Captures feint-heavy disruption without a generic noun-name. |
| `quill` | Quill | Oryn | Scribe | Soren | **Oryn** | Measured, compact name for a range tactician. |
| `renji` | Renji | Takeshi | Kento | Raiden | **Takeshi** | Grounded martial-arts name for a disciplined striker. |
| `titan` | Titan | Atlas | Onyx | Goliath | **Atlas** | Strong anchor identity without a literal size label. |
| `zuri` | Zuri | Asha | Ziva | Sora | **Asha** | Light, memorable name for a mobile angle-breaker. |
| `voss` | Voss | Vale | Orren | Voss | **Vale** | Reserved, exact name for a pattern-reading tactician. |
| `pip` | Pip | Pico | Pax | Puck | **Pico** | Small, lively and easy to call out. |
| `sefu` | Sefu | Omari | Amani | Kofi | **Omari** | Warm, confident name for a patient meter defender. |
| `raze` | Raze | Kross | Krail | Breaker | **Kross** | Strong competitive callout for an anti-guard specialist. |

## Compatibility invariants

- Stable fighter IDs remain exactly as listed above. No IDs, roster slots, file paths, sprite keys, voice keys, clip names or portrait indices are renamed.
- Fighter order, combat values, moves, passives, hitboxes, hurtboxes, biographies, aliases and signature-move names remain unchanged.
- The canonical playable baseline remains 15 fighters. The other 15 entries remain the separately documented expansion roster; this pass does not claim that expansion fighters are selectable in the shipped build.
- The game title **Potreby** is unchanged.
- The imported `unpacked-source-v0.5.0/` tree remains untouched as historical recovery material; its original labels are retained for provenance, not used as the active runtime name source.
- Unassigned concept-only character strips keep their source labels. The selected Blop strip is updated to Bront because its stable ID matches the canonical fighter.

## Updated surfaces

- Canonical C17 runtime roster and JSON fighter registry.
- Portrait metadata and documented expansion roster.
- Fighter profiles, schema, and app roster metadata.
- Legacy host control hint, roster/audio documentation, frame-data labels, and project references.

## Verification expectations

CI should run the Potreby combat, round-director, HYR AI/engine, native-host smoke and JSON/schema checks. A metadata edit alone is not evidence that the complete game was built or launched.

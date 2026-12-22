# Potreby library ingestion

## Source archive

- Library path: `/Potreby/Consolidated Production Library/Potreby_Complete_Fighting_Library_v1.zip`
- Size: 142,911,318 bytes
- SHA-256: `29212037be7451e9787eb6397373bb3951bdb7baeb2734f585e5b623567121b2`
- `Manifests/library-index.v1.json` records 53 files and hashes. The full archive remains the immutable provenance source in the Library; it is not copied as a 142.9 MB opaque Git object.

## Reconciled production content

| Library concept | DAK implementation | State |
|---|---|---|
| Canonical fighter art 01–15 | `assets/assets.v1.json`, `assets/fighters/` | Fifteen SVG atlases × 64 frames = 960 frames, seven clips each; staged in PR #765 |
| Forty combat technique families | `data/arsenal.v1.json` | Forty-technique catalog inherited by all fifteen canonical fighters; staged in PR #765 |
| Fifteen approved fighter identities | `data/fighters.v1.json` | Fifteen selectable slots |
| Final Ray arena concepts | `data/arenas.v1.json`, browser preview | Thirteen stages with distinct palettes and pixel-art backgrounds |
| Obelisk Drift / Tidal Lattice | Final Ray background layer | Abstract geometry only |

Processed reference-sheet hashes:
- `roster-01-15.png`: `c752b78e86de7e1a87391a94dbe672679476dae1db081b65f5844655c0ec1657`
- `roster-16-30.png`: `d88478e74560352cd5a64a96b1ca4d22b80d4f17cbbde7ad018e3857720d2507`

The 16–30 sheet contains candidate identities only; the approved roster is exactly fifteen. Current SVG atlases, not old contact sheets, are the animation source of truth.

## Exclusions

WAV/MP3, audio manifests and audio modules are not imported into Potreby. Legacy ZIPs, old snapshots and duplicate contact sheets remain in the source archive instead of being nested into the production tree.

## Native integration boundary

Final Ray is live in the browser 1×1 preview. The legacy X11 source still has nine hard-coded arenas and a 30-entry legacy fighter table; it does not consume the thirteen-stage catalog, the canonical fifteen-fighter selection or native SVG atlas playback. Native integration and browser/native simulation parity remain release gates.

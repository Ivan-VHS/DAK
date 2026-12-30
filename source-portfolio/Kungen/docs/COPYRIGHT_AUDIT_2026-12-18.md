# Copyright and source-provenance audit — Kungen

**Audit date:** 2026-12-18  
**Scope:** current `main` tree at PR creation; 267 tracked paths.  
**Root license:** Apache-2.0.

## Finding

The previous `docs/method/visual-atlas.md` embedded eight externally hosted Wikimedia Commons photographs. The repository had a credits ledger identifying the contributors and permissive licenses (CC BY-SA 4.0, CC BY-SA 2.5 Colombia and CC0 1.0). The available records did not establish an infringement; however, the images remained third-party works and could carry separate image/person rights considerations.

## Action in this PR

- Removed external photo embeds from the active visual atlas.
- Replaced them with local KUNGEN-authored SVG maps for Kihon, stances, Ashi-sabaki, Maai and Renkei.
- Added an original Mae-geri phase diagram under `docs/assets/technique/mae-geri-phase-map.svg`.
- Kept `docs/reference/karate-photo-credits.md` as an archival provenance ledger, clearly marked as not used in the current edition.
- No external photographs are downloaded, copied into the repository or embedded by the current atlas after this change.

## Retained material

- Existing local SVGs under `docs/assets/` are project-authored visual documentation according to the current tree and naming/provenance context.
- Traditional terms, kata names and general movement vocabulary are not treated as ownership claims over historical karate.
- No obvious vendored third-party source tree or stored third-party font/audio/image payload was found in the tracked-path inventory.

## Risk notes and limitations

- This is a current-tree path and document review, not a legal opinion, trademark clearance, exhaustive plagiarism/similarity scan, model release review for every historical source, or audit of all remote dependencies and historical commits.
- The archival photo register preserves attribution and license information; it must not be interpreted as a blanket permission for future republication.
- Original SVGs are schematic educational aids and do not certify a technique's safety or historical lineage.

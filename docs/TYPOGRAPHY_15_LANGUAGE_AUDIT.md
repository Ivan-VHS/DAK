# Typography Audit — VHS Unified 15-Language Foundry

**Audit date:** 2027-01-01  
**Repositories in scope:** 13 accessible GitHub repositories  
**Canonical package owner:** [Ivan-VHS/DAK](https://github.com/Ivan-VHS/DAK)

## Executive result

A new, real font package has been built and passed local automated validation. It contains 15 locale-specific family profiles, 50 face/region records, 46 physical native font files and 44 WOFF2 files. It is not merely a set of CSS aliases.

**Local package verification: PASS.** The DAK GitHub Actions release workflow has been accepted but is still queued; the actual binaries have not yet been published to GitHub or committed into every consumer repository. Each consumer has an embedding workflow ready for the canonical release.

## Library audit — legacy collections

| Collection | Declared inventory | Correct count interpretation | Finding |
|---|---:|---|---|
| VHS Type Foundry 150 | 150 families | Procedural display families; Regular; TTF + WOFF2 claimed | README, catalog, checksum list, generator provenance and specimen found; the original binary release was not in the inspected Library import archive |
| TYPGRAPHIC OMEGA 150 | 150 families / 15 collections | 300 TTF + 300 WOFF2 claimed (Regular/Bold) | Registry, manifest, checksums and specimen found; experimental release; original binaries not in the inspected archive |
| Duck Foundry 150 | 150 faces / 97 family names | Upstream-derived font faces, not 150 original families | Catalog, source lock and per-face license data found; original binaries not located in the inspected archive |
| TYPGRAPHIC CORE OMEGA 133 | 133 static cuts / 7 families | 19 cuts per named family | README, CSS, build report and specimen found; engineering preview with explicit limitations |

These counts use different units and may overlap. They must not be added together and reported as unique original type families.

### Library binary check

The inspected `Ivan-VHS-Library-Imports-2026-12-28(1).zip` archive contained 13,324 entries and no `.ttf`, `.otf`, `.woff` or `.woff2` files. Library search found the design catalogues, metadata, specimens, CSS, checksums and source notes.

### Recoverable GitHub source

DAK contains four Base64 parts of a gzip-compressed legacy `build_fonts.py`, `source-bundle.tar.gz.b64` and `GENERATOR_SHA256.txt`. Potreby contains the same source-bundle Base64 payload byte-for-byte. The legacy checksum note claims an earlier build of 150 TTF + 150 WOFF2, but that particular legacy collection was not independently rebuilt in this release.

## GitHub tree audit

A recursive scan of the 13 accessible repository trees completed without truncation: 72,314 entries were inspected. At the time of the initial scan, no `.ttf`, `.otf`, `.woff`, `.woff2`, `.ufo` or `.glyphs` files were present. The new builder, package metadata, install verifier and workflows are now committed in DAK and consumer repositories.

## New consolidated package

**VHS Unified 15-Language Foundry 1.0.0**

| Measure | Verified result |
|---|---:|
| Locale families | 15 |
| Face / regional records | 50 |
| Physical native files | 46 |
| Native file formats | 40 TTF + 4 OTF + 2 TTC |
| WOFF2 files | 44 |
| Upstream license/copyright notices | 11 |
| Unique native SHA-256 values | 46 |
| Unique WOFF2 SHA-256 values | 44 |
| Native package size | 46,469,932 bytes |
| WOFF2 package size | 2,908,540 bytes |
| Local release archive | 38,167,336 bytes |

### Language family matrix

| Locale | Family | Source family | Native styles |
|---|---|---|---|
| English `en` | VHS English Sans | Inter | Regular, Bold, Italic, Bold Italic |
| Ukrainian `uk` | VHS Ukrainian Sans | DejaVu Sans | Regular, Bold, Italic, Bold Italic |
| Russian `ru` | VHS Russian Text | Noto Sans | Regular, Bold, Italic, Bold Italic |
| Spanish `es` | VHS Español Humanist | Lato | Regular, Bold, Italic, Bold Italic |
| French `fr` | VHS Français Editorial | Clear Sans | Regular, Bold, Italic, Bold Italic |
| German `de` | VHS Deutsch Precision | Roboto | Regular, Bold, Italic, Bold Italic |
| Polish `pl` | VHS Polski Clear | Carlito | Regular, Bold, Italic, Bold Italic |
| Portuguese `pt` | VHS Português Serif | Charis SIL | Regular, Bold, Italic, Bold Italic |
| Turkish `tr` | VHS Türkçe Open | Andika | Regular, Bold, Italic, Bold Italic |
| Italian `it` | VHS Italiano Humanist | Gentium Plus | Regular, Bold, Italic, Bold Italic |
| Arabic `ar` | VHS Arabic Naskh | Noto Naskh Arabic | Regular, Bold |
| Hindi `hi` | VHS Hindi Devanagari | Noto Sans Devanagari | Regular, Bold |
| Simplified Chinese `zh-Hans` | Noto Sans CJK SC | Noto Sans CJK | Regular, Bold |
| Japanese `ja` | Noto Sans CJK JP | Noto Sans CJK | Regular, Bold |
| Korean `ko` | Noto Sans CJK KR | Noto Sans CJK | Regular, Bold |

There are no artificially synthesized weights or italic faces. Arabic and Hindi use two genuine styles each; CJK regional faces are preserved in the original Noto TTC collections, with the language-specific face indices recorded in the registry. The two TTC files contain six selected region/style face records.

### Validation performed locally

- Package installer/verifier: passed.
- Exactly 15 approved locale tags and 15 language samples: passed.
- Native cmap sample coverage: passed.
- HarfBuzz shaping of all 15 locale samples: passed with zero `.notdef` glyphs.
- Arabic GSUB/GPOS and joining/mark shaping checks: passed.
- Devanagari GSUB/GPOS and conjunct/mark shaping checks: passed.
- CJK regional face and GSUB/GPOS checks: passed.
- WOFF2 decoding and sample cmap checks: passed.
- Native and WOFF2 SHA-256 manifest checks: passed.
- Eleven upstream copyright/license notices retained in the package.

### Honest scope and limitations

This release is a consolidated set of 15 script-aware locale families built from 11 licensed upstream font source packages. It is not a claim that every legacy display outline from VHS Type Foundry 150, TYPGRAPHIC OMEGA 150, Duck Foundry 150 and TYPGRAPHIC CORE OMEGA 133 has been individually redrawn into all 15 writing systems. Their source catalogues and generators remain separate legacy projects; their original binary archives were not available in the inspected Library payload.

The CJK regional faces remain in the two complete Noto Sans CJK TTC collections to preserve regional glyph forms. Web CSS uses installed platform CJK families as the fallback for those scripts; the 44 WOFF2 web files cover the other locale families. Native consumers should register or install the included TTC files so the exact SC/JP/KR regional family names resolve.

The source fonts are licensed upstream families, not newly drawn proprietary outlines. Every upstream notice is included. Native screenshot QA on Windows, Linux and macOS, high-DPI clipping/baseline review, manual type-design proofreading and consuming-app accessibility testing remain release gates.

## GitHub implementation status

### Canonical DAK repository

Committed on `main`:
- `design-system/typography/registry.v1.json` — the central 15-language contract and new consolidated-package inventory.
- `design-system/typography/typography.css` — language/script fallback contract.
- `tools/typography/build_multilingual_foundry.py.gz.b64` — reproducible compressed builder source.
- `tools/typography/install_fonts.py` — package verification and copy utility.
- `tools/typography/font-source-packages.txt` and `requirements.txt` — build inputs.
- `tools/typography/INSTALLATION.md` — local build and integration instructions.
- `.github/workflows/build-unified-typography.yml` — release build, verification, DAK asset embedding, artifact upload and prerelease publication.

The local ZIP SHA-256 is:

`10fd1917e652756ea3963322aa398334f8c7008b06cb8a293f41c763f02e5b9b`

The DAK release workflow is active but its GitHub Actions job is still queued. The GitHub release tag `vhs-typography-1.0.0` is therefore not yet confirmed as published. Local build success is not being represented as a GitHub release.

### Consumer repositories

All 11 consumer repositories on `main` now have:
- a machine-readable 15-language package descriptor,
- a workflow to download the canonical DAK release,
- archive extraction and SHA/license verification,
- a step to open a reviewable pull request containing the native and WOFF2 assets under `assets/fonts/unified-15`.

The workflows safely skip without copying anything while the canonical release URL is not yet available. Their first runs were accepted and queued; binary-asset PRs have not yet been opened.

On `main`: Pytyliki, OPlague, VentuSample, Kaskad, SAM, Kungen, Potreby, DIND, Noi, Builder-UPT and HopeYouRise.

### Protected Reaper repository

Reaper uses the existing protected-branch flow. The updated integration descriptor and a workflow that creates a follow-up pull request for the actual font assets are in [PR #1510](https://github.com/Ivan-VHS/Reaper/pull/1510), branch `feat/typography-15-language-integration`. It has not been merged; the `reaper-8-gates` check remains required.

## Remaining release gates

1. GitHub Actions must build and publish the canonical DAK release.
2. DAK must contain the actual verified binary files under `assets/fonts/unified-15`.
3. The 11 consumer embedding workflows must complete and open reviewable asset PRs; those PRs must then pass repository checks and be merged.
4. Reaper's descriptor/workflow PR must pass required checks; its binary-asset PR must then be reviewed and merged.
5. Native UI screenshot, typography and accessibility review remains to be run on the actual target platforms and applications.

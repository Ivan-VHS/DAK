# Typography Audit — Unified 15-Language Pack

**Audit date:** 2027-01-01  
**Repositories visible to the connected GitHub account:** 13  
**Canonical repository:** [Ivan-VHS/DAK](https://github.com/Ivan-VHS/DAK)

## Executive finding

The Library contains several overlapping font projects, but the binary releases were not present in the inspected cross-repository import archive. Their metadata is useful for consolidation; it is not sufficient to embed or install the fonts. The language contract is therefore registered, while binary release remains blocked.

## Library inventory

| Collection | Declared inventory | What the count means | Audit result |
|---|---:|---|---|
| VHS Type Foundry 150 | 150 families | Procedural display families; Regular; TTF + WOFF2 claimed | README, catalog, checksum list and specimen found; binaries not located in inspected archive |
| TYPGRAPHIC OMEGA 150 | 150 families / 15 collections | 300 TTF + 300 WOFF2 claimed (Regular/Bold) | Registry and asset manifest found; experimental; binaries not located |
| Duck Foundry 150 | 150 faces / 97 family names | Upstream-derived font faces, not 150 original families | Catalog, source lock and per-face license records found; binaries not located |
| TYPGRAPHIC CORE OMEGA 133 | 133 static cuts / 7 families | 19 cuts per named family | README and CSS integration found; binaries not located |

Do not add the counts together as independent original families. The inventories use different counting units and may overlap in design intent and upstream families.

## Binary verification

The inspected Library import archive `Ivan-VHS-Library-Imports-2026-12-28(1).zip` contained 13,324 entries and zero files with TTF, OTF, WOFF or WOFF2 extensions. The audit also found catalogs, specimen HTML, CSS, manifests and checksum files, but these do not substitute for the binaries they describe.

A checksum is only actionable when the corresponding file is available for hashing. The missing font payload prevents independent checksum verification, cmap inspection, glyph-outline inspection, OpenType shaping checks and installation tests.

## Technical quality notes from the source documents

- VHS Type Foundry describes a broad basic Cyrillic map and Ukrainian letters `ҐЄІЇґєії`, but its README explicitly treats the first release as an initial typographic release and calls for native-speaker proofreading, kerning, hinting and accessibility review.
- TYPGRAPHIC OMEGA describes core Latin/Cyrillic, selected Latin accents and basic Greek equivalents; it does not claim complete Latin Extended, full Greek or full Unicode. It is experimental and does not include variable-font axes.
- Duck Foundry contains 150 faces but only 97 family names. Its upstream license files must remain associated with the matching font face.
- TYPGRAPHIC CORE OMEGA contains 133 static cuts across seven named families; cuts are not equivalent to 133 independent families.

## Language target

The unified contract contains exactly these 15 locale profiles:
`en`, `uk`, `ru`, `es`, `fr`, `de`, `pl`, `pt`, `tr`, `it`, `ar`, `hi`, `zh-Hans`, `ja`, `ko`.

The Arabic, Devanagari and CJK profiles deliberately use script-appropriate system fallbacks until matching font payloads are restored. Latin/Cyrillic custom families remain optional in the stack rather than being represented as installed assets.

## GitHub findings and changes

The connected GitHub account exposes 13 repositories, all with push permissions. The Reaper repository already contains a Duck Foundry integration area with an importer, installer and verification tooling in Reaper source form. The DAK root repository is the canonical location for the new registry and stylesheet.

Each of the 13 repositories receives a small machine-readable integration descriptor identifying its UI role and the canonical DAK registry URL. These descriptors make the dependency explicit; they do not falsely claim that font binaries have been copied into every repository.

## Release gate still open

To finish binary embedding:
1. Restore the original TTF/OTF/WOFF2 releases and all matching license files.
2. Match every binary to its manifest entry and SHA-256.
3. Inspect actual cmap coverage for all 15 locale profiles.
4. Run FontTools validation and HarfBuzz shaping for Arabic, Devanagari, Japanese, Korean and Chinese.
5. Generate native and web specimens at small UI sizes and high DPI.
6. Vendor the verified assets centrally, then propagate the package to repository-specific build/install paths.

## Delivery status — verified 2027-01-01

The canonical registry, stylesheet, audit report, README, validation script, unit tests, reserved asset-layout note and GitHub Actions workflow are committed to `Ivan-VHS/DAK` on `main`.

The 15-locale integration descriptor was created and re-fetched successfully for all 13 accessible repositories:
- On `main`: DAK, Pytyliki, OPlague, VentuSample, Kaskad, SAM, Kungen, Potreby, DIND, Noi, Builder-UPT and HopeYouRise.
- Reaper: descriptor is on `feat/typography-15-language-integration` in [PR #1510](https://github.com/Ivan-VHS/Reaper/pull/1510). Direct writes to `main` are blocked by repository policy; merge requires the `reaper-8-gates` check. The PR is open, not merged; the commit status was pending with no completed check contexts at the last inspection.

All 13 descriptors declare the same 15 locale tags and point to the DAK canonical registry and stylesheet. They explicitly say that custom font binaries are not embedded. This is a verified integration-contract rollout, not a completed font-binary distribution.

The GitHub Actions workflow [Typography Registry Validation](https://github.com/Ivan-VHS/DAK/actions/workflows/typography-validation.yml) is active. Its first run was created but remained queued at the time of this audit; a passing CI result has not yet been observed. The registry structure itself was re-fetched from GitHub and checked for exactly 15 unique approved locale tags, non-empty fallback stacks and specimen text.

## Release gate still open

To finish binary embedding:
1. Restore the original TTF/OTF/WOFF2 releases and all matching license files.
2. Match every binary to its manifest entry and SHA-256.
3. Inspect actual cmap coverage for all 15 locale profiles.
4. Run FontTools validation and HarfBuzz shaping for Arabic, Devanagari, Japanese, Korean and Chinese.
5. Generate native and web specimens at small UI sizes and high DPI.
6. Vendor the verified assets centrally, then propagate the package to repository-specific build/install paths.

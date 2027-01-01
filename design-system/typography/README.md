# VHS Unified Typography

DAK is the canonical owner of the shared type system used by the Ivan-VHS repositories.

## Language system

Exactly 15 locale families are defined in `registry.v1.json`:

`en`, `uk`, `ru`, `es`, `fr`, `de`, `pl`, `pt`, `tr`, `it`, `ar`, `hi`, `zh-Hans`, `ja`, `ko`.

Each family has script-aware metadata and specimen text. The Latin families provide real Regular, Bold, Italic and Bold Italic masters; Arabic, Devanagari and CJK provide real Regular and Bold masters. No synthetic weights or slants are used.

## Consolidated package 1.0.0

The new `VHS Unified 15-Language Foundry` was built locally from 11 licensed upstream font source packages and passed automated package, cmap and HarfBuzz sample checks.

- 15 locale families.
- 50 style/region face records.
- 46 physical native font files: 40 TTF, 4 OTF and 2 complete Noto CJK TTC collections.
- 44 WOFF2 files for browser surfaces.
- 11 upstream copyright/license notices.
- Six regional CJK face records selected from the two retained TTC collections (Simplified Chinese, Japanese and Korean; Regular and Bold).

CJK regional TTCs preserve full regional glyph forms; their native internal family names are retained. Browser surfaces use platform CJK fallback stacks. Arabic and Devanagari keep their OpenType shaping tables. The package build report and per-file hashes are part of the release.

## CSS and native use

In DAK, load `design-system/typography/typography.css`. Its WOFF2 URLs target `assets/fonts/unified-15/woff2/`. Use the element's `lang` attribute so the matching family is selected.

Native applications should register the packaged files from `assets/fonts/unified-15/native/` using the platform font API. Keep TTC face indices and original CJK family names when loading Noto Sans CJK. Do not attempt to represent TTC regional face indices as WOFF2 aliases.

Example:

```html
<html lang="uk">
  <body>
    <h1 class="vhs-display">Українська типографіка</h1>
  </body>
</html>
```

For scripts with complex shaping, use a shaping engine such as HarfBuzz; do not render Arabic or Devanagari by manually placing isolated glyphs.

## Legacy collections

The Library contains several earlier foundries: VHS Type Foundry 150, TYPGRAPHIC OMEGA 150, Duck Foundry 150 and TYPGRAPHIC CORE OMEGA 133. Their catalogs use different counting units. The original binary payloads were not found in the inspected Library import archive or the initial Git tree scan, so their declared counts are not combined with the new 15-family release. The original design catalogs and generator sources remain preserved separately for future display-family migration.

## Build and verify

The reproducible builder source and pinned inputs are in `tools/typography/`. The DAK workflow builds the package from licensed Ubuntu font packages, validates it, embeds it under `assets/fonts/unified-15`, uploads an artifact and publishes a prerelease.

Local commands:

```bash
python scripts/validate_typography.py
python -m unittest discover -s tests -p "test_typography_registry.py" -v
python assets/fonts/unified-15/tools/install_fonts.py --package-dir assets/fonts/unified-15
```

Use `python assets/fonts/unified-15/tools/install_fonts.py --package-dir assets/fonts/unified-15 --target <application-font-directory>` to verify and copy an already built package.

## Release state

Local package build and automated font validation: **passed**. GitHub release publication and consumer-repository binary commits remain pending their queued GitHub Actions runs. The repository-specific `embed-unified-typography.yml` workflows download and verify the canonical DAK release before committing assets. Reaper uses a protected-branch pull request instead of pushing directly to `main`.

## Quality limitations

The package uses licensed upstream font outlines with language-specific subsets and family metadata. It is not a claim that the legacy display collections have all been redrawn into every script. Native target-platform screenshot testing, manual typography proofreading, high-DPI clipping/baseline review and consumer accessibility testing remain release gates.

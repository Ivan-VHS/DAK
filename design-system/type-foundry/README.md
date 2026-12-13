# IVHS Foundry 133

A 133-cut humanist type system for DAK/MORA and the Ivan-VHS application family. Its direction is warm, approachable, rounded and highly legible, taking the *humanist UI philosophy* associated with Ubuntu as inspiration without copying Ubuntu Font outlines or branding.

## What is included

- 133 named cuts: 19 visual families × 7 application roles (Sans, Text, UI, Display, Mono, Compact, Wide).
- A repeatable FontTools generator emitting both TTF and WOFF2.
- CSS @font-face declarations and role tokens for web surfaces.
- A Qt stylesheet adapter and per-repository role profiles.
- A validator and per-user font installer.

## Provenance — read before redistribution

The current 133 cuts are **modified derivatives of Noto Sans Regular**, not 133 independently hand-drawn master typefaces. The build applies controlled width, height, slant and optical-bow transforms, then renames each family. The glyph repertoire is inherited from the source. This is a usable first foundry release with real font binaries, but it should not be marketed as 133 unrelated original outline designs. The derivative font software remains under SIL Open Font License 1.1. See ATTRIBUTION.md and OFL.txt.

## Language support

The generated master retains the source's Latin, extended Latin, Cyrillic (including Ukrainian and Russian) and Greek coverage. Arabic, Hebrew, Indic, Thai, CJK and other scripts are handled by script-specific Noto fonts or native OS fallback. No single generated cut is claimed to cover every Unicode script.

## Build and install

Install Python 3.10+ and FontTools with WOFF2 support, and make an OFL-licensed Noto Sans Regular TTF available.

```sh
python -m pip install 'fonttools[woff]'
python build_foundry.py --source /path/to/NotoSans-Regular.ttf --output generated
python validate_foundry.py --full
python install_fonts.py
```

On Debian/Ubuntu, install `fonts-noto-core`; the generator defaults to `/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf`. To build only a sample, use `--limit 12`.

For web UI, import `ivhs-foundry-fonts.css` and keep the generated WOFF2 files in `generated/`. For native Qt UI, install the TTF cuts and use `ivhs-foundry-native.qss`. Restart desktop applications after installation.

## Typography rules

- Use UI cuts for navigation, controls and labels; Text cuts for paragraphs; Display cuts only for short headings; Mono cuts for code, logs and metrics.
- Body copy: 15–18 CSS px with 1.45–1.6 line-height.
- Enable tabular numerals for metrics and aligned values.
- Preserve user font scaling and system fallback. Never rely on a decorative Display cut for critical status text.
- Test mixed Ukrainian/Russian/English strings, especially `ҐЄІЇґєї`, and numeric columns.

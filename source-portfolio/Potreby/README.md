# Potreby

<p align="center"><strong>A native tactical fighting-game prototype with a 29-fighter roster.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="in_game_character_archive.png" alt="Potreby in-game character archive preview" width="100%"></p>

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/Potreby@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Overview

Potreby is a C++20/X11 fighting-game project targeting Linux x86_64. The active product is the native game in 02-Current-Source/v0.4.0; historical prototypes and integration material remain separate.

## Highlights

- 29 named fighters and a native Character Archive / Atlas Library.
- Versioned combat data, sprite manifests, and asset validation.
- 60 Hz combat-simulation contract.
- Reproducible Linux package and release-quality checks.

## Build and test

Requires CMake 3.20+, a C++20 compiler, X11 and libpng development headers, and Python 3.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

## Status

The transparent 15-cell combat-pose atlas maps to the 15 added fighters; the original 14 use their portrait atlas and vector fallback. The Atlas Library exposes art sources and motion-clip contracts, but not every animation clip is authored. The image above is an archive preview, not a claim of complete animation coverage.

**Explore:** [Sprite animation contract](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) · [Fighter roster](02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json) · [Releases](https://github.com/Ivan-VHS/Potreby/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Reaper motion-asset audit

[reaper-ops/motion_asset_audit.rpr](reaper-ops/motion_asset_audit.rpr) · [Integration contract](reaper-ops/README.md)

Validates stable fighter slots, motion clip declarations and the documented Linux/X11 build profile.

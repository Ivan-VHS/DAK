# VentuSample

<p align="center"><strong>Deterministic sample creation and multitrack audio production.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="docs/uiux/concept-board.svg" alt="VentuSample visual concept board" width="100%"></p>
<p align="center"><sub>Product concept preview — see the repository for current implementation status.</sub></p>

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/VentuSample@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Overview

VentuSample combines a procedural sample generator with an audio workstation. It focuses on repeatable offline audio generation, multitrack arrangement, routing, and export.

## Highlights

- Generate sample material from bounded parameters and recorded seeds.
- Arrange WAV clips, alternate takes, tracks, buses, and sends.
- Mix and export PCM16 WAV through the offline rendering path.
- Inspect audio levels and manage supported input/output devices.

## Build and test

The portable CMake profile builds the core without requiring the desktop workstation:

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

## Status

The Qt workstation is a separate desktop build profile. Optional VST3 hosting depends on the official Steinberg SDK. Audio-production and DSP ownership stays in VentuSample.

**Explore:** [Architecture](docs/) · [Visual atlas](docs/visual-atlas/IDENTITY.md) · [Releases](https://github.com/Ivan-VHS/VentuSample/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Reaper media-pipeline integration

[reaper-ops/media_pipeline.rpr](reaper-ops/media_pipeline.rpr) · [Integration contract](reaper-ops/README.md)

Validates audio metadata and deterministic offline-session plans; DSP and rendering remain native VentuSample responsibilities.

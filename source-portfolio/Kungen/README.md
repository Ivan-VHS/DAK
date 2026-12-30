# Kungen

<p align="center"><strong>A karate handbook, authored training method, and digital learning library.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="docs/assets/editorial/kungen-brandboard-v3.svg" alt="Kungen visual identity preview" width="100%"></p>

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/Kungen@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Project Atlas

[Open the interactive project map](PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Overview

Kungen organizes karate study through a structured curriculum, technique references, training notes, and a digital handbook. Its materials distinguish established terminology and sourced history from authored concepts.

## Highlights

- Learning map, curriculum plans, and practice references.
- Kihon, kata, bunkai, kumite, and movement-study material.
- Visual technique atlases and editorial templates.
- Online and offline handbook publishing.

## Build the offline handbook

~~~sh
python -m pip install -r requirements.txt
python tools/build_offline.py
~~~

The offline output is written to dist/offline.

## Scope and safety

Kungen is a personal learning and reference system, not an official federation, certification authority, or claim of authenticated lineage. Partner-dependent and higher-risk practice requires suitable instruction and supervision.

**Explore:** [Core methodology](docs/method/core-methodology.md) · [Learning map](docs/curriculum/learning-map.md) · [Training safety](docs/safety/safeguarding.md) · [Documentation](docs/) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Reaper handbook-integrity integration

[reaper-ops/handbook_integrity.rpr](reaper-ops/handbook_integrity.rpr) · [Integration contract](reaper-ops/README.md)

Checks editorial source and asset references plus curriculum prerequisite links for offline publishing.

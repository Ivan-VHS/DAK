# Nocturne Codex v1

**Component:** `DAK-NOCTURNE-CODEX`  
**Language:** Reaper  
**Layer:** Mora user-space content catalogue  
**Data:** 520 unique Russian terms across 11 categories

## Purpose

Nocturne Codex organizes the supplied vocabulary into a searchable cultural and creative reference for folklore, demonology, religious imagery, mythology, esotericism, horror writing, cosmology, symbolic objects, grief and renewal. It is a read-only catalogue, not a ritual engine and not a kernel subsystem.

## Reaper API

The source module is `kernel/duck_nocturne_codex.rpr`.

- `program_id()`, `program_name()`, `abi_version()` expose identity.
- `categories()` lists the stable category identifiers.
- `records()` returns records as `[numeric_id, category_id, term]`.
- `by_category(category_id)` returns records for one known category.
- `search_exact(text)` performs deterministic exact matching.
- `term_exists(text)` checks whether an exact term is present.
- `category_count(category_id)` counts records in a category.
- `catalogue_valid()` validates all static records.

Unknown categories and empty/invalid queries return an empty list. The module does not access files, network, microphones, cameras, devices or kernel APIs.

## Taxonomy

- `infernal_lore` — Инфернальная мифология и демонология (43 records)
- `occult_practice` — Оккультные практики и символы (48 records)
- `omens_psychology` — Знамения, восприятие и состояния сознания (34 records)
- `dark_atmosphere` — Мрачная атмосфера и паранормальные мотивы (61 records)
- `death_apocalypse` — Смерть, катастрофы и апокалипсис (55 records)
- `mythic_creatures` — Мифические существа и образы (28 records)
- `sacred_objects` — Религиозные образы, предметы и тексты (50 records)
- `sacred_light` — Свет, вера и спасение (44 records)
- `cosmology_fate` — Космология, судьба и воздаяние (51 records)
- `places_objects` — Пространства, архитектура и предметные метафоры (46 records)
- `grief_transformation` — Утрата, внутренние переломы и обновление (60 records)

## Safety and interpretation

This catalogue records language and motifs found in folklore, literature, religion, mythology and horror fiction. It does not claim that demons, possession, curses or supernatural forces are real. Terms such as *сонный паралич*, *галлюцинации*, *бредовое состояние*, *мания*, *судороги* and *кома* are not supernatural diagnoses; the catalogue must never be used to interpret a health condition as possession or to recommend an exorcism instead of appropriate care.

No ritual instructions, sacrifice procedures, coercive practices, medical advice or real-world targeting are implemented. Symbolic entries are descriptive only.

## Build and maturity

The root CMake install rules package the Reaper source under `share/duck/reaper/system` and the metadata under `share/duck/catalogs`. This is source-level packaging. It does **not** claim that a Reaper compiler ran, that Mora registered a launchable app, or that a native UI/provider is already connected.

Promotion gates:
1. Compile the module with the pinned Reaper toolchain.
2. Run Reaper parser/runtime tests for valid/invalid categories, exact lookup, empty queries and catalogue integrity.
3. Add a versioned Mora app manifest and connect it to the actual app catalogue/launcher.
4. Verify the app in a booted Mora session before marking it integrated.

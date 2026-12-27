# VentuSample Production Concept Catalogue — 133

**Source:** `VentuSample_Full_66_Sheets_RPR.xlsx` (66-sheet GDD supplied for this task)  
**Catalogue version:** 1.0.0  
**Runtime boundary:** deterministic offline audio/DSP only

## What was added

The native engine now exposes the workbook's 133 production concepts through `productionConceptCatalog()` and `findProductionConcept()`. Each entry keeps its original workbook code, display name and one of the twelve family labels. Lookup accepts an exact code or exact display name. Catalogue validation checks the total count, UTF-8 identifiers, duplicate codes/names and stable-ID hash collisions.

The catalogue is metadata and discovery infrastructure. A row in the catalogue is **not** automatically an executable DSP processor. The workbook's `.rpr` sections use generic `apply_dsp(..., preset: "...")` placeholders and do not define the algorithms, state, parameter contracts or runtime bindings needed to treat every row as production DSP. The repository's bounded `.vas` language and its real Quantum Audio plug-in registry remain the execution path for verified effects.

## Implementation state

The registry deliberately separates three states:

| State | Count | Meaning |
|---|---:|---|
| `implemented` | 5 | A matching, existing native operation and source evidence were identified. |
| `partially_covered` | 4 | Related behavior exists, but the workbook's complete profile/range is not implemented. |
| `catalog_only` | 124 | Registered as a concept; no matching production implementation was verified in this change. |

The five verified matches are:

- **LUFS Meter K-Weight** — `src/audio_loudness.cpp`, `analyzeIntegratedLoudness`.
- **True Peak Scanner** — `src/mastering.cpp`, windowed-sinc true-peak measurement used by mastering.
- **Stereo Correlation** — `src/stereo_phase.cpp`, windowed left/right correlation analysis.
- **DC Offset Remover** — `src/mastering.cpp`, optional per-channel DC removal.
- **Dither Triangular** — `src/generator.cpp`, seeded TPDF dither in WAV export.

The four partial matches are **Micro-Timing Drift**, **Velocity Humanizer**, **Ghost Note Injector** and **Swing Groove Shaper**. The generator already has seeded onset jitter, swing timing, ghost-snare events and randomized per-hit audio levels; the MIDI velocity map is not yet implemented. Those behaviors are narrower than the workbook's full anti-machine-gun profile; they are not represented as complete implementations.

## Concept families

1. Микро-гуманизация и грув — 11 concepts.
2. Аналоговая сатурация и краски — 11.
3. Компрессия и динамика — 11.
4. Эквализация и тональный баланс — 11.
5. Реверберация и пространство — 11.
6. Дилеи и эхо-системы — 11.
7. Модуляция и движение — 11.
8. Сэмплерный движок и чоппинг — 11.
9. Барабанный синтез и перкуссия — 11.
10. Бас и контроль низких частот — 11.
11. Деградация, глитч и лоу-фай — 11.
12. Мастеринг, анализ и контроль — 12.

## Workbook values that remain targets, not verified results

- The repeated `<0.15 ms / block` budget is a workbook target. No benchmark in this change establishes that every concept meets it.
- The Humanization Matrix's ±4–18 ms timing, ±5–14% velocity, ±3–9 cent pitch and ±80 Hz filter-jitter ranges are requirements for future implementation, not measurements of current generator output.
- The 64-track / bus / send routing and master-bus targets are workbook architecture requirements. This catalogue change does not implement or certify a full multitrack DAW or live audio host.

## Build and API

`src/production_concept_catalog.hpp` exposes the C++20 API:

```cpp
const auto& concepts = ventu::productionConceptCatalog();
const auto* lufs = ventu::findProductionConcept("МАСТЕРИНГ-01");
```

`src/native_dsp/production_catalog_guard.c` provides bounded C11 UTF-8 ID validation and stable FNV-1a hashing for catalogue identifiers. It is linked into `ventusample_core` and covered by a standalone C test as well as the C++ catalogue test.

This change does not claim a real-time DAW, VST/AU host, hardware audio driver, or execution support for the workbook's generic `.rpr` pseudocode.

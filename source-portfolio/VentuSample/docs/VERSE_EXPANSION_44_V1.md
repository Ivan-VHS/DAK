# VentuSample — Verse-derived offline audio product portfolio v1

The native registry API is implemented in `src/verse_product_catalog.hpp` and `src/verse_product_catalog.cpp`. Its invariant tests live in `tests/test_verse_product_catalog.cpp`.

## Scope

The registry records 44 independently identified audio product directions (L01–L44), including sample workflow, DSP, analysis, provenance, arrangement, rhythm, soundscape and render diagnostics.

It is a real native catalog API, not a claim that all 44 audio engines or user interfaces have shipped.

## Native stack

- C++20 for application/domain and catalog integration.
- C11 for bounded DSP primitives.
- Qt 6 Widgets remains optional for the desktop surface.
- Offline rendering remains the execution model. This portfolio does not add DAW hosting, VST/AU hosting or live audio capture.

## Registry API

The native namespace `ventu::portfolio` exposes:
- `catalog()` — immutable 44-entry view;
- `find(productId)` — stable-ID lookup;
- `findBySourceLine(sourceLineId)` — source-line lookup;
- `validate(error)` — ordering, completeness, uniqueness and maturity validation.

All entries currently use `SpecifiedNotImplemented`. The catalog deliberately does not imply that the described product backends exist.

## Repeated chorus

L21–L24 map to four unique products. The repeat triggers a second design and verification pass without creating duplicate product IDs.

## Completion requirements

Each future product must preserve deterministic seeds where applicable, bounded PCM input/output, explicit DSP parameters, render provenance, signal integrity tests and the existing offline-only trust boundary.

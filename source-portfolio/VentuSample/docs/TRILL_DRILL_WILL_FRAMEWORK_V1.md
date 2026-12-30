# Trill Drill Will Framework v1

**Repository:** VentuSample  
**Module:** `trill_drill_will`  
**Status:** native C++20 event-map and arrangement-planning slice

## Purpose

Trill Drill Will is an original phrase-design framework for building repeatable musical event maps and arrangement arcs. It sits beside VentuSample's existing musical timebase, genre contracts, pattern-cycle analysis and renderer; it does not create a second audio engine.

## Three composition modes

- **Trill** emphasizes melodic triplet ornaments, swung subdivisions and rolling upper-register event patterns.
- **Drill** emphasizes half-time snare placement, syncopated kick events and bass glide markers.
- **Hybrid** combines selected behaviors under the same bounded phrase and section model.

These are broad musical arrangement concepts. The framework does not reproduce a specific artist, recording, sample or protected composition.

## Request and output

A request contains mode, BPM, bar count, swing percentage and a deterministic seed. The v1 guardrails are 60–180 BPM, 1–64 bars and 50–68% swing.

The planner returns:
- a 960-PPQ timeline;
- sorted role/tick/velocity/articulation events;
- contiguous Intro, Theme, Variation, Breakdown and Outro sections where the requested length permits them;
- section-level target density and tension metadata.

The local PRNG is seeded per request. It does not mutate process-wide random state.

## Integration boundary

This initial slice produces an event map only. It does not render PCM, import samples, write MIDI files, host plug-ins, open audio devices or run inside a real-time callback. The output can be adapted by the existing VentuSample arrangement and MIDI systems in a separately verified integration. No renderer behavior is changed by this commit.

## Build and test

The module is a standalone C++20 library target and is covered by a CTest executable:

```sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

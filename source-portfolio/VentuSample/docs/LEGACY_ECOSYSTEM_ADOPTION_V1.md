# Legacy ecosystem adoption — VentuSample

**Canonical owner for all portfolio audio, DSP, sampling, stems and audio plugins:** VentuSample.

This is the migration boundary for old audio workstreams. Other repositories may define UI entry points or exchange versioned metadata, but they do not gain a second audio engine.

## CineForge — source is already present

The earlier **Hollywood Stem & Sample Engine** concept is represented by the current CineForge implementation:
- `src/cineforge.cpp` / `src/cineforge.hpp` — generator implementation and API.
- `src/cineforge_dialog.cpp`, `src/cineforge_window.cpp` — desktop UI surfaces.
- `docs/CINEFORGE.md` — pack format, deterministic generation, output and limitations.

The current implementation renders offline, emits a manifest and audio assets, and uses bounded deterministic generation. Descriptive prompts are metadata, not neural text-to-audio. A deterministic reflection chain is not physical room reconstruction. Attack/Body/Tail synthesis layers are not an ML stem-separation system. Preserve these limitations in every UI and export report.

## Jungelist-Massive — recover the seed, not imaginary assets

The historical **Jungelist-Massive** workstream is assigned to the VentuSample catalogue. Only its identity as a Massive Jungle Catalog Workstream/seed survives in the available history. The exact source collection, taxonomy, BPM/key metadata, loop families, rights and asset provenance must be recovered before any real pack entries are added. The machine-readable record keeps it in `seed_recovery_required`; no missing audio files are fabricated.

## Reconcile 20 / 66 / 133 as separate catalogues

Current source and documentation distinguish:
- 20 first-party built-in plugins;
- 66 Audio Suite DSP processors;
- 133 Quantum Audio Engine module identities.

These are different registries and execution surfaces, not one count of 219 interchangeable plugins. The 133-module engine maps catalogue entries to a smaller set of reusable, tested DSP kernels. The 66-effect suite has a separate offline processor API. Preserve stable IDs and actual dispatch-path tests; marketing names do not imply 133 distinct low-level algorithms.

## Plugin and Stochastic Router boundaries

The Stochastic Router is an offline first-party processor with deterministic seed-based routing. Plugin manifest discovery is metadata-only. A plugin cannot execute until a reviewed in-process handler is attached. The SDK is not a sandbox; arbitrary DLL/SO loading, marketplace installation and unreviewed code execution remain disabled.

## V7–V14 recovery

The surviving conversation summary retains the V7–V14 wave labels but not a reliable item-by-item feature definition. The current feature matrix, audio architecture, DSP contracts and plugin platform are the source of truth. Each old stage must be reconstructed from source or original specifications and cross-checked against current code before it becomes a new task or maturity claim.

## Portfolio integration rule

- DAK/Mora may present a VentuSample launcher and versioned pack metadata.
- Reaper may validate language-level or manifest contracts; it does not own duplicate DSP kernels.
- Pytyliki does not host audio modules.
- OPlague may inspect files and provenance, not execute media payloads.
- Kaskad may own mathematical definitions and proofs, not audio rendering.
- MEMENTO/SAM/Ynifed may exchange task, archive or decision metadata, not audio engines.

The machine-readable crosswalk is `ecosystem/legacy-work-adoption.v1.json`.

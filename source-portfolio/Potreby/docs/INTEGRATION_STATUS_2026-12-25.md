# Potreby integration upload — 2026-12-25

This change set is based on the current repository `main` tree, not on the older standalone 0.4.0 source archive used by a local package fixture. The current native C++/X11 game, data tables, and the more recent Reaper round/BO3/replay modules remain authoritative and are not replaced.

## Added in this change

- Optional Reaper combat-calibration helpers and an acceptance test.
- A replay-v1 provenance envelope and an acceptance test.
- Reaper CI checks for both modules and both acceptance tests.
- Documentation for the calibration model, repository ownership boundaries, and release checklist addendum.

## Explicit non-changes

- The calibration helpers are not wired into `step_world`; no claim is made that they alter the active combat simulation.
- The replay-dump envelope is a data contract; host-side filesystem persistence is still not implemented here.
- The old archive's `main.cpp`, root CMake files, and older source/data snapshots are not copied over current `main` because they predate the current 0.4.0 code.
- The 456-point patches remain preserved inputs; their recorded baseline hashes were not used for a fuzzy application.
- No audio-production module, PCM generator, or device backend is added to Potreby. Audio waveform fields remain event metadata; synthesis remains owned by VentuSample.
- DAK host integration, Reaper runtime acceptance outside the pinned CI job, X11 graphical smoke testing, and final sprite animation are not certified by this change set.

The standalone Linux package produced from the older source fixture is intentionally not published as a current release candidate.

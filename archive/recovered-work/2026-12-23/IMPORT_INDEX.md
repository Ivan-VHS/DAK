# DAK — recovered work archive

This folder preserves source snapshots recovered from the saved work library on 2026-12-23.

## Contents
- `dak-universal-loader/`: loader source, native host probe, Reaper flow profile, safety documentation, target matrix and CI workflow.
- `hardware/`: DABI64/native hardware interface source snapshots, tests and host hardware contract.
- `desktop-shell/app.js`: preserved desktop-shell UI source snapshot.

## Status and validation
These files are imported as a dated archive for review. They are not silently copied over the live repository paths and are not a claim that every component is integrated into the current build.

The loader package's 10 unit tests passed in the saved extracted package before this import. That result does not prove physical hardware operation or validate the separate hardware-transfer snapshots. Review the source and adapt the files to the current repository layout before any production adoption.

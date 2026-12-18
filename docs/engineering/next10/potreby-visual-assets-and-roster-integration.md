# Potreby — NEXT-10 visual asset and roster integration

**Goal:** carry static key art and the 90-sheet production ModKit into the native DAK game package, then turn the requested Ivan/Mora concepts into individually testable game assets without confusing promotional art with playable sprites.

## Evidence and current boundary

- Potreby is registered as a native first-party user-space game in Duck's Games category through the native application catalog, Mora workbench registry and package-contained launcher manifest.
- The recovered 0.2.0 C++20/X11 executable retains its existing 16-fighter roster and is built from the hash-pinned source archive.
- The 1672×941 key art, 90-sheet XLSX ModKit and ZIP delivery package are separately supplied and hash-recorded in the artwork manifest; the full-size binaries are not copied into this source commit.
- The eight workbook profiles are concept-art sheets, not registered playable fighters. Ivan and Mora are target custom fighter IDs and are not selectable in the recovered 0.2.0 executable.
- Native app state remains `needs-build` until the package binary exists and passes package-boundary checks. The current baseline is Linux/X11 only.

## Ten implementation gates

| # | Work item | Acceptance evidence | Status |
|---:|---|---|---|
| 1 | Register Potreby as first-party Duck Games application | Native catalog, Mora workbench and QProcess launcher resolve to the package-contained binary | Present in integration branch |
| 2 | Preserve static key-art provenance | Manifest records source artwork dimensions, hash and static-only scope | Added |
| 3 | Preserve ModKit provenance | Manifest records workbook sheet count and delivery-file hashes | Added |
| 4 | Freeze custom fighter scope | Ivan/Mora target identities; eight visual sheets remain concept-only until mapped | Recorded |
| 5 | Export Ivan and Mora sprite atlases | Separate transparent atlases with integer pixel scale, palette limits, frame bounds and pivots | Pending |
| 6 | Implement animation sets | Idle, walk, dash, startup, active, recovery, hitstun, blockstun, knockdown, KO and victory frames have timing | Pending |
| 7 | Add collision and move data | Per-frame hurtboxes/hitboxes, startup, active, recovery, cancel windows and damage are versioned | Pending |
| 8 | Integrate custom fighters | Ivan and Mora are selectable and use the Potreby combat resolver | Pending |
| 9 | Add presentation and QA | Atlas import, palette limits, silhouette checks, golden frames, visual diff and reduced-flash checks pass | Pending |
| 10 | Qualify package release | Linux/X11 build, CTest, Xvfb smoke test and native catalog state=ready | Pending |

## Non-claims

This increment does not claim the static artwork is a gameplay screenshot, the eight concept profiles are playable, Ivan/Mora have been added to the recovered executable, or that the package is launch-ready before a target build. No Windows/macOS, GPU, kernel-renderer, audio-device or online-play support is inferred.

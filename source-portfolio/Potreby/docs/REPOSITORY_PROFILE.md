# Potreby — repository engineering profile

Potreby is a tactical fighting game delivered as one explicit native host build. The repository also preserves product canon, source snapshots, Reaper reference code, DAK integration contracts, a historical C++0.1.0 core prototype and art provenance. A file's presence does not make it canonical, runtime-approved or release-ready.

## Visual identity

The interface reference uses a restrained instrument-panel palette: deep background #11110F, primary panel #191916, raised panel #20201B, primary text #F2F0E6, muted text #97968A and signal yellow #F2E52E. Keep readable contrast, visible control boundaries and named semantic roles. Do not rely on color alone to communicate gameplay state.

## Repository and build ownership

| Path | Responsibility | Qualification boundary |
|---|---|---|
| .github/ | CI, tagged release and Reaper reference checks | Workflow success is tied to a commit and target |
| 01-Product-Canon/ | Product decisions and identity | Product authority; open conflicts must be respected |
| 02-Current-Source/v0.4.0/ | Active game source, fighter/arena data, Reaper prototype and native host | Versioned source snapshot used by default build |
| 03-DAK-Integration/ | DAK schemas and adapters | Contract/prototype; not DAK desktop certification |
| Potreby/ | Historical C++20 core prototype 0.1.0 | Built/tested in a separate CI project; not linked into the active 0.4.0 game |
| Art/, Manifests/, atlases/, artwork/, characters/ | Source art and manifests | Candidate/provenance data is not automatically shipped |
| include/, src/, tests/ | Root C++ research/reference material | Not compiled by the default root CMake project |
| modules/polyglot-native/ | Optional C11 interop substrate | Not a universal compiler or sandbox |
| tools/ | Validation and release utilities | Must be deterministic and safe on malformed input |

The root CMake file adds only 02-Current-Source/v0.4.0 as the default application target. The nested CMake project builds the native source/main.cpp executable, links X11 and libpng, and registers native application checks. Root src/, include/ and tests/ are not silently merged into a second executable.

## Runtime boundary

The source baseline contains fourteen named fighters and nine arenas. Each fighter plans a ten-input sequence that resolves across eight combat cells. Local Arcade/Story, Versus, Training and Gallery paths, profile persistence and match logging are present.

This remains a playable prototype. The Linux/X11 host does not establish a finished production game, complete frame animation, online PvP, rollback netcode or native DAK desktop session. Root combat/replay research code is separate from the active host.

## Cross-repository ownership

- Reaper owns language grammar, semantics, FlowIR, verification, lowering and language tooling. Potreby .rpr files use a pinned reference path; this is not the shipped C++ game runtime.
- DAK owns kernel, desktop/session, DABI64, package and privilege/capability policy. Potreby stays a user-space game.
- Pytyliki owns host characterization and bounded measurements. Potreby consumes build evidence; it does not tune hardware.
- OPlague owns driver/package inspection and authorized device lifecycle. Potreby reuses only conservative archive-validation patterns.
- VentuSample is the sole audio/DSP owner. Potreby's content policy prohibits audio-production modules.
- Kaskad contributes exactness, bounds and reproducible computation patterns.
- SAM contributes fail-closed evidence and mandatory-check policy. Test prediction never replaces required checks.
- Kungen contributes structured content provenance and editorial traceability; its unrelated curriculum is not a gameplay dependency.

See docs/ECOSYSTEM_CALIBRATION_V1.md for the peer audit scope and ownership decisions.

## Build and verify

Requirements: CMake 3.20+, a C++20 compiler, X11 development headers and libpng. From the repository root:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure --no-tests=error
    python tools/validate_data.py
    cmake --build build --target package

The registered Python CTest gates run when Python is installed. See docs/RELEASE_ENGINEERING_V1.md and contracts/quality-calibration.v1.json for release gates. The default executable is build/bin/potreby. An X11 display is required for the interactive window; CLI/self-tests run headlessly.

## Asset and content discipline

Fighter and arena IDs are stable data, not name-based coupling. Every asset requires an identifiable source and redistribution status. Candidate rosters, atlas previews and archived images do not become runtime content merely by being committed. The portable package excludes art until asset rights and runtime admission are verified.

Potreby does not include an audio-production or DSP subsystem. The native game consumes six explicitly assigned MP3 files through its lightweight FFplay music player; the source manifest remains the identity/provenance contract, and official CI release packages exclude user-supplied tracks pending separate redistribution-rights clearance. Reaper, DAK, polyglot and peer capabilities remain behind explicit interfaces and are not claimed as integrated without executable evidence.

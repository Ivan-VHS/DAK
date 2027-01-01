# Validation report — 2026-12-28

Environment: Python 3.13.5, Linux x86_64, CMake 3.31.6, GNU C++ 14.2.0. Cargo was not available in the build environment.

- `python -m compileall -q builder_upt desktop`: passed.
- `python -m pytest`: 20 passed.
- `python -m builder_upt.cli --version`: reported 1.0.0.
- `builder-upt doctor`: completed and captured to `BUILD_HOST_DIAGNOSTICS.json`.
- Example CMake project detection and plan validation: passed.
- Example CMake Release configure + compile through Builder-UPT executor: passed.
- Build output was placed in the external per-user cache `/home/oai/.cache/Builder-UPT/builds/examples`, not within the source tree.
- Successful execution receipt written outside the source tree.
- Portable ZIP packaging created with file inventory and SHA-256 checksums.
- Original Reaper `.rpr` planner and test fixture are retained in the release archive.
- The original desktop GUI from open PR #2 is retained under `upstream-pr2/`; the root `desktop/` GUI is the expanded implementation.
- Windows PyInstaller/Inno Setup recipes and a multi-OS Python CI matrix are included but were not executed in this Linux environment.

Not validated: Windows GUI runtime, Windows native executable / MSI / MSIX, macOS app packaging and notarization, Linux system package formats, cross-architecture builds, Rust/Cargo adapter in this environment, code signing, remote CI and clean-machine installation. These are documented as limitations, not claimed as passing release gates.

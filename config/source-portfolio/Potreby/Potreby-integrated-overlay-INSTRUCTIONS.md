# Potreby integrated source overlay

This archive contains repository-relative paths for the release-quality and ecosystem-calibration integration. Extract it at the root of an existing `Ivan-VHS/Potreby` checkout, preserving the path structure. It intentionally does not contain a replacement root `README.md`, `LICENSE`, game source tree, art assets or peer-repository source code.

```sh
unzip -o Potreby-integrated-overlay.zip -d /path/to/Potreby
cd /path/to/Potreby
python tools/release_quality.py version
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure --no-tests=error
python tools/validate_data.py
cmake --build build --target package
```

The release-quality suite is now registered in CTest when Python is available. CPack is configured to emit `bin/` and `share/` at the archive root, matching the existing Potreby installer contract. A GitHub tag release remains blocked until the exact source version passes every job.

## Verification boundary

The code and workflow syntax checks and nine release-tool tests passed locally. The complete CMake/CTest/CPack/package/manifest/checksum path was also exercised with an isolated C++ fixture that mirrors Potreby's observed root/subdirectory build layout and output directory. That fixture is not the Potreby game itself: the actual game C++ build, Xvfb game-window check, repository data validation and GitHub Actions remain unverified here because the complete checkout could not be fetched. GitHub API writes were rate-limited, so this archive has not been committed or opened as a PR.

## Cross-repository integration boundary

The eight peer repositories are represented by source links and capability/ownership calibration in `ecosystem/README.md` and `docs/ECOSYSTEM_CALIBRATION_V1.md`. Their code is deliberately not copied into the game: Reaper owns language services, DAK owns OS/privilege policy, Pytyliki host measurements, OPlague driver lifecycle, VentuSample audio/DSP, Kaskad exact research computation, SAM merge governance, and Kungen its handbook/curriculum. The calibration covers 104 selected product modules and 70 quality-profile modules; source audit provenance is retained in the linked repositories.

# Kaskad Studio — Native Desktop v1

**Application:** Kaskad Studio  
**Native host:** Windows x64, Win32 API + GDI, C++17  
**Supporting core:** portable C++17 repository/workspace layer and existing Kaskad C11 search API  
**Status:** first native desktop implementation; Windows packaging and runtime acceptance are gated by the Windows CI job

## Product role

Kaskad Studio is the local research and repository workspace for Kaskad and its cooperating Ivan-VHS repositories. It is an orchestration and authoring surface, not a second implementation of the mathematics, Reaper language, Pytyliki validators or any other repository's business logic.

The canonical ownership boundaries remain:

- **Kaskad:** mathematical definitions, theories, claim registries, dependency graphs, source vectors, proof records, counterexamples and research evidence.
- **Reaper:** the `.rpr` language, canonical frontend/runtime, language tooling and the supported native C17 compiler subset.
- **Pytyliki:** independent C11 validation kernels, bounded K3 conformance, registry/schema validation and computational evidence.
- **Other repositories:** their own build systems, source contracts and desktop/CLI applications. Studio calls their declared tools; it does not copy their internal source or pretend to replace their native applications.

A successful build, a passing test, a finite computation or a green repository status never becomes a mathematical proof by presentation.

## Native application layout

The Win32 desktop contains three working zones and a command surface:

1. **Repository / Library:** the eight-repository workspace list, local checkout status, source explorer, path filter and topic filters for claims, proofs, evidence, source, and documentation.
2. **Workbench:** UTF-8 source/document viewer and editor for supported text formats. Open, edit and explicit SAVE are local file operations.
3. **Inspector:** repository identity, remote URL, linked local path, responsibility description and scientific/implementation boundary reminders.
4. **Command Deck / Output:** configure, build, test, Git inspection and confirmed local Git operations, Reaper tools/reference CLI, Pytyliki profile/measurements, cross-repository search and dual-engine K3 arithmetic; command output remains visible in the lower panel.

Keyboard shortcuts: Ctrl+O open source, Ctrl+S save, Ctrl+Shift+F workspace search, F7 build, Ctrl+F7 test.

## Implemented in this milestone

| Capability | Implementation | Qualification |
|---|---|---|
| Repository catalog | Kaskad, Reaper, Pytyliki, DAK, VentuSample, OPlague, Ynifed and MEMENTO | Static product catalog; local checkout must be linked |
| Workspace linking | Detect sibling folders and manually link a selected checkout | Linking itself does not clone/fetch/pull/push; those are separate, explicit Git command-deck operations |
| Source explorer | Bounded recursive file inventory and topic filters | Skips VCS/build/dependency directories; text sources up to 4 MiB are indexed |
| Source editor | Native multiline editor, strict UTF-8 loading, explicit atomic save | 1 MiB editor buffer; files outside the selected linked checkout are read-only; saves only inside that checkout |
| Cross-repository search | Reuses `kaskad_search_file` from the existing C11 search library | Offline, explicit files; maximum 5,000 scanned files and 250 stored matches; native line/query/path limits apply |
| Git management | Working-tree status, branch inventory, create a branch or switch to an existing branch, stage-all + commit, fetch/prune, fast-forward-only pull and push current branch | Commit, pull and push require confirmation; `--force` and arbitrary shell execution are not exposed; remote PR creation remains outside this milestone |
| Configure/build/test | CMake profiles for CMake repos and Cargo profile for OPlague | Runs upstream build/test commands; does not certify scientific claims |
| Reaper tools and authoring | `reaper-c.exe` version/capabilities/frameworks/tokens; Reaper reference CLI token, plugin, product, embedded-target, language/architecture/ecosystem catalog commands; `--check --json` and confirmed bounded runtime for selected `.rpr` | C17 is a partial subset; full reference check/runtime uses Reaper's own interpreter process, not a Python UI/runtime embedded in Studio; execution may have effects and requires confirmation |
| Pytyliki profile and measurements | Runs `pytyliki-workbench-cli --profile --json` and `--suite --repeat 3 --json` | Read-only profile and bounded host measurements; results apply to the recorded host/run and are not mathematical results |
| Kaskad exact K3 | Invokes the official `kaskad_k3` package (`add`, `subtract`, `multiply`, `parse_k3`) through the repository's Python 3.11+ interpreter | Arbitrary-precision exact finite K3 reference semantics from Kaskad; output is a calculation, not a proof |\n| Pytyliki bounded K3 | Runs `pytyliki-k3` add/sub/mul as a second, independently maintained engine | Strict-canonical signed-int64 bounds only; it is not the arbitrary-precision reference and may reject values outside its domain |
| Source-backed claim browsing | Opens canonical claim registries, dependency graphs, proof and evidence records through the explorer | No generated verdict; the source record remains authoritative |

## Upstream integration matrix

The Studio uses the public CLI/build surfaces already declared by each repository.

| Repository | Native/build integration | Boundary |
|---|---|---|
| Kaskad | Root CMake/C11/C++17 build, C11 search/registry, Python reference package compile and full unittest suite | Exact arithmetic uses the official `kaskad_k3` package; the existing C registry still exposes only the implemented document-search action |
| Reaper | CMake build, `reaper-c` capabilities/frameworks/tokens; reference CLI `--check` and bounded runtime | Full `.rpr` semantics remain in Reaper's reference interpreter; the C17 backend remains partial |
| Pytyliki | CMake targets `pytyliki-workbench-cli`, `pytyliki-k3`; profile/suite measurement and focused K3 test profiles | K3 is signed-int64 bounded and does not replace Kaskad's arbitrary-precision reference semantics |
| DAK | Root CMake configure/build/test | MORA host desktop and tested C contracts are not a complete kernel/user session |
| VentuSample | Root CMake with `VENTU_BUILD_DESKTOP=OFF` and tests enabled | Core/toolchain build; no audio modules or DSP are reimplemented in Studio |
| OPlague | `cargo metadata`, `cargo build --workspace --all-targets`, `cargo test --workspace` | The upstream repository remains the authority for its Rust/Slint application and read-only device contracts |
| Ynifed | Root CMake configure/build/CTest | C11 decision and validation library remains owned by Ynifed |
| MEMENTO | Root CMake configure/build/CTest for native RIFT libraries | The separate Qt 6 desktop application remains a separate product |

## Build profiles and paths

The Studio uses `<repository>/build/studio` for normal configure/build profiles. **Kaskad is the exception:** its Configure/Build/Test profile uses `<Kaskad>/build/studio-workspace`, so a running `kaskad_studio.exe` in `<Kaskad>/build/studio/native/studio/Release` is never overwritten by the same build operation. Kaskad BUILD also runs `compileall` over `src` and `tests`; Kaskad TEST runs the native CTest suite and the full Python unittest suite with `PYTHONPATH=src`. Pytyliki's focused K3 tests use the separate `<Pytyliki>/build/studio-tests` directory so the test profile does not change its normal CLI build.

Examples of commands issued by the Studio:

```powershell
# Reaper / DAK / Ynifed / MEMENTO
cmake -S <repo> -B <repo>/build/studio -DCMAKE_BUILD_TYPE=Release
cmake --build <repo>/build/studio --config Release --parallel 2
ctest --test-dir <repo>/build/studio -C Release --output-on-failure

# Kaskad (isolated self-build)
cmake -S <Kaskad> -B <Kaskad>/build/studio-workspace -DCMAKE_BUILD_TYPE=Release
cmake --build <Kaskad>/build/studio-workspace --config Release --parallel 2
ctest --test-dir <Kaskad>/build/studio-workspace -C Release --output-on-failure
python -m compileall -q src tests
PYTHONPATH=src python -m unittest discover -s tests -v

# VentuSample core-only profile
cmake -S <repo> -B <repo>/build/studio -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON

# Pytyliki tool profile
cmake -S <repo> -B <repo>/build/studio -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build <repo>/build/studio --config Release --target pytyliki-workbench-cli pytyliki-k3 --parallel 2

# Pytyliki K3 tests use a distinct directory
cmake -S <repo> -B <repo>/build/studio-tests -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build <repo>/build/studio-tests --config Release --target pytyliki-k3-tests pytyliki-k3 --parallel 2
ctest --test-dir <repo>/build/studio-tests -C Release -R kaskad-k3 --output-on-failure

# OPlague
cargo metadata --format-version 1 --no-deps
cargo build --workspace --all-targets
cargo test --workspace
```

## Local workspace setup

Choose the parent directory that contains the repository checkouts, for example:

```text
D:\\Work\\Ivan-VHS\\
  Kaskad\\
  Reaper\\
  Pytyliki\\
  DAK\\
  VentuSample\\
  OPlague\\
  Ynifed\\
  MEMENTO\\
```

Each checkout must already exist locally and contain Git metadata. Missing repositories can be linked individually. Studio does not clone source automatically; remote fetch/pull/push are explicit Git command-deck actions.

## Build Kaskad Studio

Requirements: Windows 10/11 x64, Visual Studio 2022 C++ Desktop workload, Windows SDK, Git, CMake 3.16+ and Python 3.11+ for the Kaskad reference package. Use CMake 3.21 or newer for the complete DAK/VentuSample companion profiles. OPlague's Cargo workspace requires Rust 1.85 or newer. Reaper reference CLI actions require the Reaper Python package/interpreter; Pytyliki and Reaper native actions require their upstream toolchains.

```powershell
cmake -S . -B build/studio -A x64
cmake --build build/studio --config Release --target kaskad_studio
ctest --test-dir build/studio/native/studio -C Release --output-on-failure
```

The executable is generated under `build/studio/native/studio/Release/kaskad_studio.exe` with Visual Studio generators.

The portable C++17 core and source-catalog test can also be built on Linux/macOS; the Win32 executable is intentionally available only on Windows.

## Explicit non-goals / unavailable capabilities

This first native Studio milestone does **not** implement:

- KMIR, a Kaskad mathematical typechecker, a proof kernel or formal proof assistant;
- a claim-graph visualizer or an automatic reclassification engine;
- Reaper's complete reference runtime reimplemented in native C17, full LSP/DAP parity, profiler UI or debugger UI; Studio can invoke the repository-owned reference CLI but does not embed it;
- arbitrary-precision K3 in Pytyliki's bounded signed-int64 engine;
- automatic external peer review, mathematical novelty/priority checks or scientific recognition claims;
- repository cloning, merge/rebase conflict resolution, remote GitHub PR/review/issue creation, cloud workspace synchronization or account access;
- a generic terminal/shell or arbitrary command-line execution box.

These capabilities remain in their owning repositories or remain planned work. The Studio does not relabel absent APIs as available.

## Verification boundary

The portable C++17 core has catalog and source traversal tests. The CI workflow separately builds/tests the portable core on Linux and compiles the actual Win32 executable on Windows. The application is considered build-verified only after the Windows Actions job succeeds for the exact PR commit. The desktop UI must be run on Windows for visual, DPI, keyboard and accessibility acceptance; CI compilation does not substitute for that manual runtime review.

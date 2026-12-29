# Kaskad Studio — native desktop architecture and capability contract

**Status:** native Win32/C11 desktop target and portable repository-policy components are implemented on a dedicated branch. The Windows executable is not considered verified until the Windows Actions build completes.  
**Target:** kaskad_studio  
**Platform:** Windows x64 / MSVC; portable C11 contract tests on non-Windows hosts.

## Purpose

Kaskad Studio is the integrated desktop environment for the local Kaskad repository. The static website remains a publication/reader surface; Studio is the working environment for editing, navigation, source search, Git, native builds and tests.

It is built as a native Win32 application in C11. No WebView, JavaScript frontend, Python GUI or embedded browser runtime is introduced.

## Functional surfaces

| Surface | Implemented behavior | Authority |
|---|---|---|
| Research navigation | Foundations, K3 theory, algebra/topology, classical crosswalks, proofs, open problems, counterexamples, applied models, evidence, tracks, schemas, tests, native tools, integrations and CI | studio_catalog.c and canonical repository paths |
| Repository Explorer | Bounded recursive source inventory, section filters, generated-directory exclusions and reparse-point avoidance | repository.c |
| Native Editor | UTF-8 open/edit, explicit Save/Save As, unsaved-change prompts, same-directory temporary writes and atomic replace | win32_main.c |
| Corpus Search | Asynchronous multi-file search with file/line provenance, backed by existing C11 search API | ks_repository_search → kaskad_search_file |
| Native function registry | Real function IDs, maturity, routes, entry points, boundaries and action availability | fa_registry_items, fa_registry_action_available |
| Git | Status, working/staged diff, history, branches, current-file stage/unstage, staged commit, branch create/switch, fetch, fast-forward-only pull and push | Explicit local git.exe adapter |
| Native build/test | CMake configure, build Studio/all native targets, CTest Studio/all native suites | Explicit local cmake.exe and ctest.exe adapters |
| Reaper | Version, native capability list, token catalogue and bounded scalar i64 expression evaluation | Reaper reaper-c.exe |
| Pytyliki | Read-only host profile, bounded measurement suite and strict K3 parse/format/arithmetic | Pytyliki native CLIs |

Long-running search and peer operations run on worker threads so the Win32 message loop remains responsive.

## Repository bounds

- Inventory is limited to 4096 file records and recursion depth 16.
- Individual source files are limited to 4 MiB.
- Generated/dependency trees such as .git, build, node_modules, virtual environments and common caches are skipped.
- Reparse points are not traversed.
- Search query size is limited to 256 UTF-8 bytes; stored results are capped and truncation is reported.
- The viewer/editor rejects binary files, embedded NUL data and invalid UTF-8.
- Search reuses the existing native C11 API; this does not add an alternative JavaScript/Python index.

## Git operation contract

Git is selected explicitly by path. Studio does not locate or download Git.

- Read operations: status, working/staged diff, recent log and branch list.
- Local mutation: stage or unstage the current repository-owned file, commit already-staged changes, create and switch branches.
- Remote operations: fetch/prune, pull using --ff-only, push. These require explicit confirmation.
- File arguments are validated relative paths passed after --; branch names use a conservative ASCII subset; commit messages are single-line and bounded.
- Git hooks may run during a commit. The application warns about this before committing.

## Peer repository contracts

### Reaper

The Reaper adapter uses the local C17 reaper-c.exe tool for version, capabilities, token listing and bounded scalar i64 evaluation. This is not a full .rpr parser, compiler, program executor or the entire Reaper runtime. Token inspection is not presented as semantic validation.

### Pytyliki

The Pytyliki Workbench CLI supplies a read-only local profile and bounded measurement suite. Its K3 CLI supports strict parse/format/add/subtract/multiply in signed int64. It is not arbitrary precision, PAD/RAW or the complete Kaskad mathematical semantics. Measurements are host empirical evidence, not proof.

### CMake / CTest

The user selects local cmake.exe and ctest.exe. Studio invokes only fixed commands:
- configure the repository root as Windows x64 into build/native;
- build the Studio target or all native CMake targets;
- run the Studio CTest suite or the top-level native CTest suite.

No arbitrary flags or command strings are entered through the application.

## Mathematical and migration boundary

Kaskad's canonical mathematical records remain authoritative. Reaper owns .rpr grammar and semantics. Studio performs lexical coloring only; it does not parse or execute arbitrary .rpr code. Pytyliki contributes independent bounded native checks, and its output is not promoted to proof status.

This target does not implement a formal proof kernel, theorem verifier, complete claim-graph engine, arbitrary-precision native K3 runtime or full symbolic CAS. Existing Python reference code and JavaScript validators remain separately tracked migration obligations; Studio does not silently invoke them as a native runtime.

## Build and verification

Windows x64:

~~~powershell
cmake -S . -B build/native -A x64
cmake --build build/native --config Release --parallel 2
ctest --test-dir build/native -C Release --output-on-failure
cmake --install build/native --config Release --prefix dist/kaskad-studio
~~~

Portable C11 contract tests:

~~~sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --parallel
ctest --test-dir build/native --output-on-failure
~~~

The [Kaskad Studio Native Desktop workflow](../.github/workflows/kaskad-studio-native.yml) is configured to build all native targets on Windows x64, run CTest, install the app and upload Kaskad-Studio-windows-x64.zip as a 30-day workflow artifact.

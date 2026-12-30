# Upstream and conversation reconstruction

Research performed 2026-12-28 against the available ChatGPT Library/search results and `Ivan-VHS/Builder-UPT` GitHub history.

## Confirmed repository material

- `main` at reconstruction time: `bbb86ca1075fd42f7428fdf6bfc2a69802495e390d58ac91660f4664a60a9d1b`.
- The repository's main tree was limited to a 13-byte README and `reaper-ops/{README.md,build_graph.rpr,test_build_graph.rpr}`.
- Merged PR #1 added a Reaper declarative planner with deterministic dependency-first ordering, duplicate/missing dependency and cycle rejection, plan-only semantics, and artifact-receipt comparison. The original `.rpr` implementation and test fixture are preserved in this release archive.
- Open PR #2 (`feat(ui): add native project foundry`, head `gui/native-art-direction-2027` (`00f968bc59fa6efee760f1aba328f1777b1778edfb2dc5cef7e0a011f9dca1a2`)) contained an initial native Tk/Python GUI for CMake/Cargo, toolchain inventory, log output, explicit build confirmation and cache-based output. This was recovered and expanded into the included native workbench, while keeping the source tree unchanged.

## Available Library / previous-work material incorporated

- `IVHS_EXE_PLATFORM_ARCHITECTURE.md`: build/release platform matrix, Windows executable and installer formats, macOS bundles/notarization, Linux packages, checksums, signing, SBOM, workflow and update/distribution concepts.
- Production readiness audit: reproducible builds, locked dependencies, clean installation, checksums, provenance, SBOM/license checks, and release gates. Its central rule is retained: do not mark unimplemented or unverified release targets as DONE.
- Earlier supplied EXE-builder requirements: project/target detection, build and package automation, native executables and installer concepts, cross-platform delivery and Git integration. This archive deliberately performs no Git write or remote release publication.

## Product decisions

- Keep Reaper build-graph planning and native UI as first-class product parts.
- Expand the build orchestration beyond CMake/Cargo to common local toolchains, but keep each actual build command explicit in a reviewed manifest.
- Do not turn a project inspector into an auto-execution agent. Planning is read-only; execution requires separate confirmation.
- Keep output outside source trees and do not fetch toolchains or project dependencies automatically.
- Include a release checklist to mark MSI/MSIX, signed/notarized installers, package-manager deployment, mobile, WASM, Docker, remote build and update systems as not yet implemented until verified on their target hosts.

## Scope limitation

This reconstruction uses available Library search and conversation context; it cannot guarantee that every historical chat ever created is indexed or retrievable. The GitHub tree, merged PR and open PR were independently inspected. No repository files, branches, releases or pull requests were modified by this task.

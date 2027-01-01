# DAK legacy peer snapshot disposition

**Snapshot:** 2026-12-21, DAK `main` compared with standalone peer `main` trees.  
**Method:** recursive Git trees; compare paths relative to the DAK `projects/<peer>/` prefix and exact Git blob SHA.

## Measured project snapshots

| Peer | Snapshot files | Exact match with current peer | Same relative path, changed content | DAK-specific paths |
|---|---:|---:|---:|---:|
| Reaper | 431 | 152 | 265 | 14 |
| Pytyliki | 332 | 185 | 139 | 8 |
| OPlague | 293 | 148 | 135 | 10 |
| VentuSample | 288 | 155 | 120 | 13 |
| **Total** | **1,344** | **640** | **659** | **45** |

These numbers prove the directories are mixed snapshots, not clean mirrors. In particular, 659 files share a relative path with the standalone repository but have different content. The 45 remaining files are not found at matching paths upstream and may hold DAK-specific integration or historical material.

## Finding 1 — submodule path drift

`.gitmodules` currently declares peer submodules beneath `ecosystem/` and `federation/`; it declares `projects/kaskad` but not `projects/reaper`, `projects/pytyliki`, `projects/oplague` or `projects/ventusample`.

By contrast, `federation/repositories.v1.json` and `DEPENDENCIES.md` describe the four latter paths as the pinned peer checkouts. The DAK root CMake also uses paths below `projects/reaper`, while separately adding the Reaper CMake project from `ecosystem/Reaper`.

**Action:** choose one canonical pinned checkout location per peer, update manifests and documentation to match, and inventory every reference before moving or replacing any tree.

## Finding 2 — mixed duplicate and divergent peer snapshots

The `projects/` directories contain identical upstream files, modified versions at the same relative paths, and DAK-only files. Treating them as a clean submodule or deleting them wholesale would discard local deltas.

**Action:** classify each path by role (canonical mirror, DAK adapter, generated projection, deprecated artifact, unique integration material). Preserve the 45 unique paths and review the 659 changed-path files individually before migration.

## Finding 3 — legacy Reaper IPC target

The root `CMakeLists.txt` declares `duckos_desktop_ipc` from `foundation/desktop_ipc.c` plus `projects/reaper/src/system.c` and `projects/reaper/src/dabi64_desktop.c`. The complete root CMake file does not link that target into another target or test.

The same CMake file builds `dak_reaper_system_abi` from `native/reaper/src/` and links the active DAK ABI and desktop conformance tests to that library. This is strong evidence that the `projects/reaper` IPC library is a legacy deprecation candidate.

**Action:** do not remove it in this audit. First check non-CMake downstream users and public build instructions; then port any required behavior into the canonical DAK-owned `native/reaper` ABI, prove compatibility, run the full native build and test suite, and only then retire the old CMake target and obsolete sources.

## Required retirement gates

1. Resolve the canonical peer checkout path and exact source pins.
2. Search all CMake, source, test, packaging and documentation references to each `projects/<peer>` path.
3. Map all 659 changed-path files and preserve the 45 DAK-specific paths.
4. Port any required Reaper desktop/system ABI behavior to `native/reaper`.
5. Verify CMake targets and downstream interfaces.
6. Run clean configure/build, CTest, sanitizers and relevant QEMU/host checks.
7. Remove a snapshot only after its consumers have migrated and provenance is retained.

**Status:** audit complete; no project snapshot, library target, source file or local delta is deleted by this change.

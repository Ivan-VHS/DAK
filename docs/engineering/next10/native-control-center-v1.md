# NEXT-10 — Native Mora Control Center v1

**Task:** replace the browser-required DAK repository Control Center with a native Qt 6 Widgets window in the existing Mora host desktop.
**Branch:** `feat/native-control-center-workbench-v1`
**Primary workstream:** DAK host desktop / system UI
**Primary language:** Reaper for application policy; C11 for the bounded path-validation mechanism; C++20/Qt 6 Widgets for the existing native host UI adapter.
**Scope:** repository component catalogue only. This does not turn the host desktop into a kernel-launched DAK session and does not migrate the separate HTML desktop demonstration or hardware panel in this slice.

## Known / Inferred / Unknown

- **Known:** `desktop-native/src/main.cpp` and `desktop_window.cpp` launch the Qt 6 host desktop; `ApplicationCatalog::rootPath()` is available; `desktop-native/CMakeLists.txt` already builds C and C++20 and has an offscreen smoke test.
- **Known:** `control-center/catalog.json` is the current machine-readable component catalogue. `docs/DAK_DESKTOP.md` clearly separates the HTML demo from the native Qt host desktop.
- **Known:** the project requires a meaningful changed C source file and regression coverage for executable-source changes; C11 is the default C standard in the affected desktop target.
- **Inferred:** the safest first native port is a Qt dialog owned by Mora, reading the existing catalogue without executing entries or changing the catalogue schema.
- **Unknown:** CI's exact Qt installation profile and whether the offscreen backend supports every widget detail. The existing desktop smoke job is the initial integration gate.
- **Unknown:** some catalogued paths may intentionally be absent or partial; opening such entries must fail visibly without changing their status.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect DAK ownership, native desktop entrypoints, catalogue schema and build gates | Read AGENTS, language profile, desktop spec, `ApplicationCatalog`, `DesktopWindow`, native CMake and current Control Center metadata | Incomplete path inventory; inspect relevant files before coding | High | Verified |
| 2 | Define a bounded C11 repository-relative path policy | C API rejects absolute paths, traversal, empty/dot segments, reserved characters and overlong paths; preserves UTF-8 relative paths | Cross-platform separator differences; normalize in Qt and reject backslashes in C | High | In progress |
| 3 | Add positive/negative/boundary regression coverage for the C11 policy | CTest executable covers valid files, UTF-8, traversal, POSIX/drive/UNC absolute paths, malformed segments and length limit | C compiler warnings; use target C11 flags and fix warnings | High | Predicted |
| 4 | Implement a Qt 6 Control Center dialog over `control-center/catalog.json` | Schema validation, search, group filter, component selection, details and visible status | Malformed/partial catalogue; fail closed and show a clear error | High | Predicted |
| 5 | Gate local opening and GitHub navigation | C11 validation + canonical-path containment check; GitHub URL restricted to HTTPS github.com | Symlink escape or invalid external link; deny and report | High | Predicted |
| 6 | Integrate the dialog into Mora's native host desktop | Native toolbar/menu entry calls the dialog using the actual `ApplicationCatalog::rootPath()` | Avoid disturbing application grid, keyboard shortcuts or existing status bar | High | Predicted |
| 7 | Add offscreen Control Center smoke coverage | Desktop smoke invocation constructs and shows the dialog from the real DAK root; CTest timeout bounded | Headless platform plugin limitations; follow existing offscreen test conventions | Medium | Predicted |
| 8 | Integrate C11 target and tests into `desktop-native/CMakeLists.txt` | Clean configure/build for `duckos-desktop` and path-policy test; CTest focused tests pass | Qt SDK or mobile-continuum dependency missing locally; use existing CI build as platform evidence | High | Predicted |
| 9 | Update user-facing documentation and Control Center map | README/docs point to native Mora menu; HTML is labelled optional demo, not the required desktop Control Center | Do not misrepresent kernel compositor or OS-native session maturity | High | Predicted |
| 10 | Review diff, run focused verification and open draft PR | Compare base/head; inspect changed files; C test and existing offscreen desktop smoke; report remaining CI state accurately | CI queue or unavailable Qt runner; leave draft and record checks not observed | High | Predicted |

## Execution record

- **Stage 1:** repository reconnaissance completed from current source and policy files.
- **Stage 2:** C11 validator added in `foundation/repository_path_policy.c`; the policy's narrow standalone test was compiled and run in the current environment after mirroring the source contract. The committed target still needs the DAK CI build.
- **Stage 3:** C11 tests added under `desktop-native/tests/test_repository_path_policy.c`.
- **Stages 4–6:** Qt dialog, checked local/remote open actions and Mora toolbar entry added; Qt compile has not yet been observed.
- **Stages 7–8:** offscreen smoke mode and CMake targets/tests added; CI verification pending.
- **Stage 9:** README, desktop documentation, Control Center guide and catalogue's main-application pointer updated.
- **Stage 10:** draft PR and review pending.
- **Known limitation:** C11 validation is lexical; canonical filesystem containment is enforced by the Qt adapter immediately before opening. No kernel compositor, driver authority or HTML application logic is claimed as migrated.

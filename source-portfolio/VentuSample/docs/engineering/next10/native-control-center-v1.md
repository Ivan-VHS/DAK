# NEXT-10 — VentuSample Native Control Center v1

**Task:** make the VentuSample component catalogue available as a native Qt 6 Widgets dialog from the existing audio workstation.
**Branch:** `feat/native-control-center-workbench-v1`
**Primary workstream:** domain-integration-engineering (VentuSample owns the audio product UX).
**Primary language:** C++20/Qt 6 for the existing desktop; C11 for the bounded repository-path policy. Reaper remains the cross-project policy language.
**Scope:** read-only repository navigator only. Preserve offline DSP, render identity, presets, pack formats and the separate optional HTML preview.

## Known / Inferred / Unknown

- **Known:** `MainWindow` owns the Qt menu bar; `VentuSample` is an optional Qt 6 Widgets target; project C/C++ standards are C11/C++20; the root build already has CTest and C11 DSP targets.
- **Known:** `control-center/catalog.json` is the existing catalogue source; `CONTROL_CENTER.md` currently makes its HTML page the primary navigator.
- **Known:** the product remains an offline audio workstation; no live audio-device or driver behavior is part of this change.
- **Inferred:** the native dialog can load the existing catalogue unchanged and present search, status, details and safe navigation.
- **Unknown:** a packaged release may not contain the whole source checkout. Local-file navigation therefore requires a detected checkout or `VENTUSAMPLE_ROOT`; otherwise the catalogue should fail closed rather than opening paths against an arbitrary current directory.
- **Unknown:** Qt 6 is not installed in the current execution container; CI/release build is the authoritative full compile gate.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect product ownership, Qt shell, CMake, catalogue, CI and continuity rules | `AGENTS.md`, workstream map, `MainWindow`, CMake and existing Control Center metadata reviewed | Missing UI entry point; use the existing menu bar | High | Verified |
| 2 | Define the C11 repository-relative path contract | Reject absolute paths, traversal, malformed segments, reserved characters and overlong paths; strict C test | Unicode/path separator differences; UTF-8 bytes and slash-only contract | High | Verified (strict GCC test) |
| 3 | Add native Qt catalogue dialog | Existing catalogue schema loads with bounded size; search, category and status details work | Malformed metadata; reject visibly | High | Implemented; Qt CI pending |
| 4 | Add safe local and GitHub navigation | C11 path validation plus canonical-root containment; HTTPS host constrained to GitHub repository | Symlink escape / unsafe file association; reject or open parent folder | High | Implemented; Qt CI pending |
| 5 | Integrate dialog into MainWindow | Visible menu action opens modal native dialog, no browser or server | Preserve audio controls and worker lifecycle | High | Implemented |
| 6 | Register native library and dialog in CMake | C11 library linked, Qt desktop target includes the dialog | Qt optional; core-only build must still work | High | Implemented; Qt CI pending |
| 7 | Add C and Qt offscreen regression tests | Boundary C tests and `QT_QPA_PLATFORM=offscreen` dialog test pass, including embedded portable resource | Headless Qt plugin availability; use installed Qt CI target | Medium | Implemented; CI pending |
| 8 | Align Control Center validator with native assets | Python metadata validator requires source dialog and C policy, not browser assets | Preserve independent browser preview check only as optional | High | Implemented |
| 9 | Update product docs and language manifest | README/CONTROL_CENTER explain native menu; manifest records C++20/C11 roles; NEXT-10 refreshed | Avoid suggesting native hardware/live audio work | High | Implemented |
| 10 | Review, run focused tests and open a draft PR | Diff review, strict C test, Qt build/CTest in release CI; report exact results | Qt compile cannot be run locally if SDK absent | High | Predicted |

## Execution record

- Repository and routing review complete. Implementation started before the forecast file was materialized; subsequent work follows this rolling gate.
- **Stage 2:** C11 validator boundary test compiled and passed with strict GCC warnings (`-std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`).
- **Stage 3:** Qt 6 dialog added; it validates the existing catalogue schema and renders search, groups, status and component details.
- **Stage 4:** local opens use C11 validation and canonical repository-root containment; non-text files resolve to their containing folder; remote links are constrained to the VentuSample GitHub repository.
- **Stage 5:** MainWindow menu action opens the dialog modally.
- **Stage 6:** CMake includes the C11 policy target and Qt dialog.
- **Stage 7:** C11 and Qt offscreen regression targets added. Qt test now also constructs a resource-only dialog and verifies local access is disabled; full Qt build/test remains pending.
- **Stage 8:** Control Center metadata validator now checks native source and test files, not HTML bundle dependencies.
- **Stage 9:** README, architecture and Control Center guide identify the native Qt dialog as primary; HTML remains optional preview. The catalogue is embedded in the application resource, so portable builds can browse it without shipping the source tree.
- **Stage 10:** draft PR and GitHub CI review pending.
- No Qt build or UI test is marked Verified until an actual Qt toolchain run completes.

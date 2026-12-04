# DAK File Workbench — NEXT-10

## Outcome
Integrate safe, local file-workbench workflows into the existing native MORA shell. Preserve the Reaper/Pytyliki ownership split, user-selected scope, read-only defaults and existing desktop build graph. Do not turn DAK into a general desktop file manager service or scan host disks in the background.

## Known / Inferred / Unknown
- **Known:** MORA already has a native Qt file browser, file metadata inspection and SHA-256 verifier actions.
- **Inferred:** These existing actions can be consolidated into one MORA workbench entry without creating a second shell.
- **Unknown:** Windows-specific filesystem behavior, long-path support and clean-host packaging are not verified in this change.

## Ten stages
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Extend the existing Files action into a unified native workbench | Existing Qt desktop; clean compile and offscreen smoke test | Keep the UI adapter thin | High | Ready |
| 2 | Add metadata and streaming SHA-256 inspection | Stage 1; known digest vectors and read-error fixture | Hash only on explicit request | High | Ready |
| 3 | Add exact duplicate discovery without mutation | Stage 2; equal-content and same-size-different-content fixtures | Bound file count and bytes | Medium | Predicted |
| 4 | Add two-folder comparison in read-only mode | Stable directory inventory; left/right fixtures | Do not imply sync | Medium | Predicted |
| 5 | Add rename dry-run and conflict visualization | Plan API; collision and Unicode fixtures | No writes until reviewed confirmation | Medium | Predicted |
| 6 | Add write-ahead local operation journal and rollback for supported rename | Stage 5; crash/recovery tests | Incomplete rollback must be visible | Medium | Predicted |
| 7 | Add ZIP preview and bounded extraction policy | Archive parser and limits; traversal fixtures | Keep archive parsing in owned adapter | Low | Predicted |
| 8 | Add keyboard navigation, MORA Light/Dark and accessibility states | Stable workflow; named UI profiles | Do not fork MORA tokens | Medium | Predicted |
| 9 | Verify Windows x64 portable packaging and long-path behavior | Windows CI and clean runner | Linux CI is not Windows evidence | Medium | Predicted |
| 10 | Publish feature matrix and exact acceptance evidence | Stages 1–9; documented statuses | Never label planned tools implemented | High | Predicted |

Only work completed and verified by tests may be marked implemented. Native UI changes do not authorize driver, kernel, host-configuration or background filesystem access.

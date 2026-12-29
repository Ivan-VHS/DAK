# NEXT-10 — OPlague Workbench view v1

## Known / Inferred / Unknown

**Known**
- The existing Reaper workbench policy covers static configuration, driver and package metadata, PE/DLL inspection, compatibility, snapshots, provenance and history.

**Boundary**
- All view actions remain inspection-only. No driver installation/removal, package extraction/execution, DLL loading/injection, firmware mutation or network fetch is introduced.

**Unknown**
- The native toolkit and exact renderer path exercised in every supported deployment.
- Whether platform accessibility APIs and full input routing are available on all targets.
- No pixel-level or end-to-end host integration is claimed by a semantic Reaper view model.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inspect current read-only workbench contract | Use the existing workbench shell and native inspector ownership | Ten screen IDs and explicit capability map | No duplicate parser implementation | High | Verified |
| 2 | Add semantic workbench navigation and view tree | Give native host a stable accessible page model | Ten screen descriptors, eleven nodes | Keep page roles tied to existing policy | High | Implemented |
| 3 | Verify all screen/capability bindings | Catch drift between navigation and authorization | Reaper tests validate each page capability | Runtime invocation still required | High | Written; not run |
| 4 | Connect static inspector panels | Render the existing bounded metadata outputs | Host integration tests over synthetic fixtures | Never parse unbounded packages in UI | Medium | Predicted |
| 5 | Add provenance and report previews | Keep evidence traceable and secrets filtered | Export-local and provenance tests | Keep external transfer disabled by default | High | Predicted |
| 6 | Add accessibility and keyboard order | Support keyboard navigation and announcement | Focus traversal and accessible-name tests | Native accessibility API unknown | Medium | Predicted |
| 7 | Add responsive inventory tables | Support wide and narrow device/package lists | Viewport fixtures and overflow assertions | Preserve full metadata via scroll | Medium | Predicted |
| 8 | Harden action-to-host dispatch | Keep policy decision ahead of every service call | Forbidden-operation regression matrix | No privileged host route is added here | High | Predicted |
| 9 | Run static/native inspector regression matrix | Validate Reaper policy with existing parser tests | Reaper check and native parser tests | External target fixtures may be absent | Medium | Predicted |
| 10 | Document supported formats and maturity | Make limits clear in the UI and release notes | Source-linked format table and test evidence | No claim of driver compatibility beyond fixtures | High | Predicted |

## Current milestone

The local semantic view source and regression fixtures have been added to the task branch. A Reaper executable was not present in the current execution environment, so runtime checks are still pending; no test pass is claimed here. Native rendering and host event dispatch remain later integration stages.

# OPlague Function Access Audit v1

**Scope:** native inspection workbench, CLI/library tools, integrations and evidence/report workflows.

## Current GUI routes

| GUI surface | Existing actions |
|---|---|
| Devices | Refresh and filter Windows PnP inventory |
| Package validation | Inspect INF/ZIP, batch inspection, hashes and bounded metadata |
| Metric Lab | Compare normalized profiles |
| Compatibility | Exact hardware-ID candidate plan and policy-gated JSON dry-run |
| Hardware/Game | Collect supported hardware snapshot, load benchmark JSON and export report |
| Header | Project quality profile, motion settings, budget planner |

## Implemented capabilities with missing or incomplete GUI routes

The feature matrix also declares Authenticode inspection, architecture mapping, UDRV v1 inspection, OPL v1 read-only workflows, batch reports, Evidence Case v1, DRIVE-LENS pseudonyms/provenance, versioned snapshots and offline diffs, Clinical Systems advisory checks, Reaper manifest exchange and Pytyliki metric cross-check.

The current desktop source contains method bodies for Authenticode selection and registry snapshot export/validation/comparison, but no corresponding visible controls. The reviewed file also has no initializer for `signature_result` or `current_report`, and no `_show_registry_output` helper definition; therefore these method bodies are not yet a reliable callable UI feature. They must be wired only after their output widgets/state are implemented and tested. Evidence Case is documented as CLI/library-only with desktop integration pending. OPL has its own CLI workflow and is not a built-in visual editor/runner in the current main window.

## Required navigation structure

1. **Inventory:** PnP list, search, hardware identifiers, manufacturer and status.
2. **Packages:** single/batch INF and ZIP inspection; UDRV manifest/hash inspection; archive-risk triage.
3. **Authenticode:** select files, inspect signer/timestamp/status, show Windows-only restriction.
4. **Architecture and compatibility:** architecture mapping, exact-ID candidate graph, dry-run plan, explicit non-certification warning.
5. **Metrics and hardware:** normalized metric comparison; supported hardware snapshot; benchmark input; source and time provenance.
6. **Reports and snapshots:** export current/batch report, save registry snapshot, validate registry, compare snapshots, inspect revision and digest.
7. **Evidence Case:** open/create/append/verify bounded local case file, with clear CLI/library route until desktop adapter is implemented.
8. **OPL Workbench:** check/run supported inspection workflows, show accepted input types and workspace/resource limits; no PE/DLL loading.
9. **DRIVE-LENS / Clinical Systems / integrations:** separate advisory panels, never safety certification or device-control actions.

## Acceptance

- Every implemented GUI method is surfaced by a visible control and keyboard-accessible route.
- Every implemented feature-matrix entry has a GUI action or a plainly labelled CLI/library route.
- Windows-only functionality is visibly platform-gated.
- No action installs, loads, extracts or executes driver packages.
- Exact hardware-ID matches remain candidates, hashes remain fingerprints, and advisory checks are not certificates.
- All report actions show output path, result, error and source provenance.

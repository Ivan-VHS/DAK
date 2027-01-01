# OPlague Device and Driver Management v1 — NEXT-10

**Task:** OPlague Device / Driver Management v1  
**Primary workstream:** Domain & Integration Engineering  
**Primary repository:** Ivan-VHS/OPlague  
**Task kind:** Code  
**Forecast note:** This record was created after the first implementation commits; completed/in-progress states below are retrospective and linked to repository evidence. It does not imply that physical-device qualification has happened.

## Known / Inferred / Unknown

**Known**
- OPlague already had detailed Windows PnP inventory, INF metadata parsing, Authenticode inspection and a proposed driver transaction design.
- The previous architecture explicitly barred all write operations and treated the transaction broker as future work.
- The desktop is a Tkinter app packaged on Windows; CI currently has a Windows desktop test/build workflow.
- Windows PnPUtil exposes supported device enable/disable/restart and Driver Store add/export/delete actions, with exact Windows-version and privilege requirements.

**Inferred**
- Keeping the UI process non-elevated by default and requiring a separately launched elevated session is the simplest initial privilege boundary for a Windows-first workbench.
- PnPUtil should remain the OS authority for Driver Store ranking; OPlague must not reproduce or override Windows' rank algorithm.
- Package rollback should be offered only when the previous package is retained and the new package is used by the intended target alone.

**Unknown**
- Physical hardware behavior for each OEM, Windows edition/build and device class.
- Complete rollback behavior after display/network loss, device disappearance, reboot or driver-store corruption.
- Whether all target devices expose the same PnP properties and whether signed catalog trust is consistently available.
- Real-world compatibility and regression rates after a new driver is selected by Windows.

## Rolling ten-stage horizon

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Reconnaissance and routing | Establish current PnP, INF, Authenticode, desktop, CI and inter-repo ownership before writes | Existing source and tests reviewed; OPlague local map and Reaper router updated | Central router may have other downstream copies; search and reconcile them | High | Verified |
| 2 | Transaction contract and native request allowlist | Every write needs a small, explicit operation vocabulary and exact target rules | Versioned plan/result model; C11 guard; negative cases reject wildcard/path injection/unknown operations | Native library compilation can differ between MSVC and GCC; compile in both CI/local harness | High | In progress |
| 3 | Windows transaction service | Implement supported PnP and Driver Store actions without command-string execution | Service prepares expiring plans; requires typed confirmation, elevation and exact revalidation | PnPUtil may affect additional Windows-ranked matching devices; disclose and require narrow evidence | Medium | In progress |
| 4 | Desktop management surface | Make supported changes discoverable without leaving a service-only API | Dedicated UI panel with device selection, stage/install/remove actions and explicit confirmation | UI modal errors and non-Windows startup behavior; test both | Medium | In progress |
| 5 | Backup, audit, recovery and rollback | Mutation is incomplete without durable evidence and constrained recovery | Pre-write intent journal, backup hash, post-state check, single-target rollback guard | Windows export layout may differ; fail closed and require manual recovery | Medium | In progress |
| 6 | Documentation and ownership synchronization | Prevent README, project contract, local policy and central router from contradicting code | Four-language README, features, architecture, project contract, AGENTS and Reaper router agree | Search for stale read-only-only statements in nested docs and schemas | High | In progress |
| 7 | Unit, negative and native tests | Verify service state gates and native request parser before system integration | Python test suite passes; C11 guard builds with warnings-as-errors; no OS mutation in tests | No physical hardware available in CI; keep tests fake-backed | Medium | Ready |
| 8 | Windows package and CI integration | Make the native guard available in source runs and frozen desktop releases | MSVC builds DLL; PyInstaller bundles it; desktop build workflow passes | PyInstaller bundle path and MSVC environment can differ; test frozen smoke test | Medium | Predicted |
| 9 | Disposable-VM and real-device qualification | Prove PnPUtil behavior and recovery outside fakes | Windows VM matrix: enable/disable/restart, stage/install/remove, fault injection and rollback; no boot-critical target | Requires disposable Windows VMs and test hardware; block release if absent | Low | Blocked |
| 10 | Final diff review, PR and release gate | Deliver a traceable implementation without overstating maturity | Validate project-contract and workstream schemas, run full tests/CI, review PR diff and limitations | If a schema, test or target gate fails, fix and reforecast; do not claim complete | Medium | Predicted |

## Current scope boundary

Implemented scope being developed:
- exact-target PnP enable/disable/restart;
- signed INF package staging;
- narrowly prepared update of one direct-ID candidate when a prior OEM package can be exported;
- removal of unused, non-boot-critical OEM packages only;
- explicit typed confirmation, elevated-session check, package revalidation and audit;
- constrained rollback for device enable/disable and a verified single-target driver update.

Out of scope for this release:
- firmware or BIOS/UEFI changes;
- device removal, forced deletion or removal of packages still in use;
- boot-critical driver modification;
- arbitrary registry/service writes or raw device IOCTL;
- automatic elevation, background mutation or payload execution;
- Linux/macOS mutation backend.

## Change log

- Initial code: native C11 request guard, Python Windows transaction service, Tkinter panel and transaction tests created in feature branch.
- Follow-on hardening: intent journal before OS write, persisted transaction history and backup integrity checks added.
- Documentation: local contract and central Reaper router updated to assign Windows user-mode device/Driver Store transactions to OPlague.
- Verification still pending: execute Python tests and native C compile; Windows CI and disposable-VM/physical-device qualification have not yet run in this session.

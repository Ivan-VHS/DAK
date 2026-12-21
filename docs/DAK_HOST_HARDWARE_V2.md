# DAK host hardware management v2

**Status:** implemented Windows host-side inventory, package export/update, and selected PnP device lifecycle workflows.  
**Boundary:** host Windows operations; not kernel-owned Duck services and not general driver-loader support.

## 1. Supported Windows operations

| Operation | Entry point | Authorization and recovery |
|---|---|---|
| Capture hardware inventory | \`python -m agent.duckos_hardware_agent snapshot\` | Local evidence collection; no host mutation |
| Export Driver Store | \`export-drivers --output ABSOLUTE_EMPTY_DIR\` | Empty destination, manifest with SHA-256 per exported file |
| Discover offered driver updates | \`scan-driver-updates\` | Queries configured Windows Update service; does not install |
| Install one selected Windows Update driver | \`install-driver-update --update-id GUID --backup-dir DIR\` | Exact GUID, operator phrase, full Driver Store export, System Restore checkpoint, native Windows Update install |
| Enable a PnP device | \`device-state enable INSTANCE --confirm "ENABLE INSTANCE"\` | Exact PnP instance, elevated administrator token, post-state verification |
| Disable a PnP device | \`device-state disable INSTANCE --confirm "DISABLE INSTANCE"\` | Exact PnP instance, elevated administrator token, post-state verification and inverse-operation attempt if verification fails |
| Restart a PnP device | \`device-state restart INSTANCE --confirm "RESTART INSTANCE"\` | Exact PnP instance, elevated administrator token, post-state verification |
| Remove a PnP device instance | \`device-state remove INSTANCE --confirm "REMOVE INSTANCE"\` | Exact PnP instance, elevated administrator token, post-state verification; does not delete its driver package |

The new lifecycle command uses PnPUtil with a fixed argument vector and \`shell=False\`. It never accepts wildcard device IDs or a command string. Exact confirmation is the uppercase operation name, one space, and the exact instance ID. The instance is queried immediately before the operation and again afterward.

## 2. Transaction and journal semantics

Each lifecycle action writes local JSONL events:
- \`preflighted\`: exact instance, elevated token and confirmation validated;
- \`applying\`: platform command is about to run;
- \`completed\`: the requested device state was observed;
- \`rolled_back\`: enable/disable postcondition failed and the inverse state was observed;
- \`recovery-required\`: the command failed, the postcondition was not observed, or recovery could not be verified.

The default journal is \`%LOCALAPPDATA%/DuckOS/hardware-operations.jsonl\`. A bounded append-only writer rejects a symbolic-link journal and flushes each event. The caller can supply a different journal path for tests or host integration.

Enable/disable are reversible state requests and the implementation attempts the inverse operation when the requested state cannot be confirmed. Restart and removal cannot be generically undone; those paths report recovery-required rather than claiming a rollback. The journal is an operator recovery aid, not proof that hardware or the OS cannot fail.

## 3. Existing package update workflow

The Windows Update driver path:
1. validates a canonical update GUID;
2. queries the current offer list and requires exactly one matching update;
3. displays the selected update and requires the exact phrase \`INSTALL <GUID>\`;
4. exports the complete third-party Driver Store into an empty destination and records SHA-256 hashes;
5. creates a Windows System Restore checkpoint;
6. re-queries the exact update ID, downloads it and installs it through the Windows Update Agent;
7. reports the returned install result and reboot requirement.

It does not auto-accept an EULA. A failed restore-point operation prevents installation. The full-store export and restore point provide recovery aids, but they do not guarantee restoration from every boot failure.

## 4. Native desktop integration

The Qt Windows adapter already uses SetupAPI and Configuration Manager to enumerate an allow-listed set of peripheral classes and enable/disable the exact selected device after a privilege and confirmation check. The independent agent CLI extends the lifecycle with restart and remove for an exact PnP instance. These are host operations, not DABI64 kernel dispatch.

## 5. Explicit scope

Implemented:
- Windows device inventory and driver metadata;
- full Driver Store export and hash manifest;
- selected Windows Update driver install;
- enable/disable/restart/remove of an exact PnP device instance;
- post-operation state verification and local journal;
- best-effort inverse operation for enable/disable verification failure.

Not claimed:
- general-purpose kernel driver loading from Duck;
- arbitrary Driver Store package deletion or forced removal;
- firmware flashing, MSR/voltage/clock writes or Secure Boot policy changes;
- universal rollback or recovery from kernel/boot failure;
- Linux/macOS PnP mutation;
- a kernel-owned DABI64 capability transport or ring-3 service boundary.

## 6. Verification

Portable tests use injected inventory, administrator and command providers. They prove exact confirmation, exact target selection, no invocation on authorization failure, fixed argv with shell disabled, postcondition checking and the enable/disable inverse-operation path.

Windows release qualification must additionally run in a disposable VM and verify supported Windows build versions, real administrator-token detection, actual PnPUtil output, device restart/removal behavior, disabled-device problem codes, journal recovery after process interruption and reboot. No fake-backend test is evidence of a live hardware operation.

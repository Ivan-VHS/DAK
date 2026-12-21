# NEXT-10 — DAK application Folder Command Decks

**Task:** define app-specific operator workbenches for the native desktop shell and the two implemented DAK application folders.

## Known / Inferred / Unknown

- **Known:** Beelzebub AV is a user-space scanner with explicit folder selection, local signatures, scan, quarantine and restore workflows.
- **Known:** Digital Necropolis has Reaper policy/view models but lists durable archive, digest/signature, journal and native-shell adapters as pending.
- **Known:** the native Qt desktop is the product shell; the root desktop directory is a browser preview, not the native application.
- **Inferred:** three-region command decks can improve capability discovery and operator evidence without inventing unimplemented native screens.
- **Unknown:** exact future shell renderer composition for the two app surfaces; host actions remain subject to capability-broker authentication.

## Rolling stages

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inventory native shell and app folders | Distinguish product shell, browser preview and actual applications | Source trees and READMEs reviewed | None | High | Verified |
| 2 | Define a DAK three-region deck contract | Align with cross-repo workbench model | Capability Index, Context Workbench, Live State / Schema / Log | Docs remain specification until renderer implements them | High | Ready |
| 3 | Document Beelzebub AV scanner deck | Preserve explicit scan/quarantine/restore lifecycle | Current Java scanner and README functions listed | Never claim kernel protection or automatic disinfection | High | Predicted |
| 4 | Document Digital Necropolis archive deck | Surface pending trusted providers | Manifest adapter states included | Do not label policy as durable archive implementation | High | Predicted |
| 5 | Document native desktop hardware deck | Distinguish telemetry, inventory and authorized state changes | Current hardware API actions and capability gates mapped | Device mutations remain explicit and bounded | High | Predicted |
| 6 | Add navigation to DAK app index | Make per-app contracts discoverable | One index links all three surfaces | Keep browser preview labelled separately | High | Predicted |
| 7 | Specify evidence labels and action semantics | Separate observed data, policy decisions and host effects | Observed/Derived/Pending/Unknown and authorization states | Avoid invented metrics | High | Predicted |
| 8 | Check references and links | Prevent stale app navigation | All deck links resolve | None | High | Predicted |
| 9 | Review against DAK safety agreement | Preserve least privilege and fail-closed behavior | No source/API/ABI change | None | High | Predicted |
| 10 | Review docs diff and repository checks | Release gate | Docs-only PR | CI may be queued | High | Predicted |

## Invariants

- Each deck uses the same three regions: left Capability Index, center Context Workbench, right Live State / Schema / Execution Log.
- Browser preview, native Qt desktop and mobile design concepts remain distinct product surfaces.
- No desktop card may represent demonstration data as live telemetry.
- Device changes require the explicit existing authorization path; the command deck grants no authority.
- Beelzebub remains a user-space scanner; Digital Necropolis remains policy/view-model plus pending trusted adapters until those adapters are actually implemented.

# OPlague File Evidence Workbench — NEXT-10

## Outcome
Apply file-workbench behavior to untrusted driver/package evidence: preview inventory, identify exact duplicate content, verify provenance and preserve read-only operation. Never install, remove, load or alter drivers or host device state.

## Known / Inferred / Unknown
- **Known:** OPlague already contains package/INF/UDRV inspection, content fingerprints, bounded inspection tools and case/report evidence workflows.
- **Inferred:** A unified inspection plan can reuse those modules while making path/resource limits and evidence statuses explicit.
- **Unknown:** Full migration of current Python compatibility tools to Reaper/Pytyliki and parity evidence is not complete.

## Ten stages
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Define a read-only file evidence plan for package inputs | Existing inspector/case model; schema fixtures | Never make a driver operation executable | High | Ready |
| 2 | Add bounded package member inventory | Existing archive parser; count/size/path tests | Reject traversal and special files | High | Predicted |
| 3 | Add streaming content identity and duplicate grouping | SHA-256 adapter; equal/different payload fixtures | Equal digest is not signature verification | High | Predicted |
| 4 | Attach source path, revision and digest to case entries | Evidence ledger; link-integrity test | Preserve append-only history | Medium | Predicted |
| 5 | Add folder/package comparison report | Stable inventory format; changed/missing fixture | Compare only; do not synchronize | Medium | Predicted |
| 6 | Add dry-run export/relocation plan | Capability contract; path/collision fixtures | No host writes in current scope | Low | Predicted |
| 7 | Reconcile Reaper policy and Pytyliki parser ownership | Versioned contracts; cross-repo tests | Avoid parallel rule engines | Medium | Predicted |
| 8 | Migrate legacy inspector automation incrementally | Reaper/Pytyliki parity; same corpus output | Keep old compatibility path until proven | Low | Predicted |
| 9 | Extend offline CI with hostile archive and fuzz fixtures | Existing workflows; malformed corpus | No network dependency | Medium | Predicted |
| 10 | Publish read-only support matrix and report examples | Stages 1–9; reviewed output | Keep inferred facts separate | High | Predicted |

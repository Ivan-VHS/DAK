# BAV unified defender — NEXT-10

**Task:** Consolidate the existing Beelzebub AV scanner, bounded event intelligence, policy contracts and native authorization gate under one BAV product surface.
**Status:** In progress. This forecast is evidence-led; it does not imply a complete endpoint-protection platform.

## Known / Inferred / Unknown

- **Known:** `apps/beelzebub-av` contains a Java 17 scanner, Swing workbench, SHA-256 indicator catalogue, EICAR detection, script heuristics, selected-tree WatchService, reversible quarantine and a separate loopback Go event bridge.
- **Known:** `foundation/security.c` contains a bounded native event evaluator and capability authorization decision. The current authorization API has no explicit BAV file-quarantine action.
- **Known:** Beelzebul's 66 rules are a read-only repository assurance scanner, not an endpoint malware engine. Red Sparrow is a separate context-review policy.
- **Inferred:** The Java scanner is the product's primary present-day file-inspection runtime; native policy remains an advisory/authorization contract until a real kernel broker exists.
- **Unknown:** A maintained, authenticated malware indicator publisher/key set is not provisioned. Do not claim current vendor-grade signature coverage or activate unsigned feeds as trusted content.
- **Unknown:** Kernel filesystem interception, process blocking, memory scanning, boot scanning and system-wide network enforcement are not present in this branch.

## Ten-stage horizon

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Establish one BAV integration map and task manifest | Existing components span Java, Go, C and repository policy | Paths, ownership, trust boundaries and maturity recorded | Stale docs; reconcile with live source | High | In progress |
| 2 | Harden Java scan completeness and resource budgets | Current CLI can exit clean despite skipped/failing files | Partial scans produce an explicit non-clean exit; file/total/time limits are bounded | Compatibility of report consumers; preserve v1 fields and add optional status | High | Ready |
| 3 | Scan ZIP contents without extraction | User-facing AV coverage gap; archive input is untrusted | Bounded entries/expanded bytes/ratio, no path writes, EICAR and hash fixtures detected inside entries | Zip bombs and malformed streams; abort as incomplete | Medium | Predicted |
| 4 | Make quarantine transitions transactional | Current blob move precedes metadata persistence | Failure preserves/restores original file; restore verifies digest and refuses symlink/overwrite | Filesystem atomic-move differences; explicit safe fallback | High | Predicted |
| 5 | Add native BAV quarantine authorization contract | Native gate has generic restore/isolate but no quarantine action | C11 tests prove default deny, all required flags and capability must be present | Not enforcement itself; document advisory boundary | High | Ready |
| 6 | Reconcile event bridge with the scanner's evidence model | Go event pipeline is separate and should remain non-destructive | Honeypot signals are tagged as telemetry, never malware verdicts/quarantine commands | Privacy/provenance leakage; retain hash-only event persistence | High | Predicted |
| 7 | Integrate BAV, Beelzebul and Red Sparrow through distinct modules | Existing names overlap but semantics differ | Product map declares separate result channels and no cross-promotion of context tags to malware verdicts | False-positive conflation; separate schemas and severities | High | Predicted |
| 8 | Update CLI/report, UI and operator documentation | Existing status text understates the Java app and overstates demo UI | Accurate readiness, incomplete coverage and available actions shown | Old clients; retain existing schema identifiers | Medium | Predicted |
| 9 | Run Java, Go, C11 and schema/CI checks | Required proof across separate runtimes | Exact commands and results recorded; failing checks repaired | Hosted CI may be required for repo checkout/dependencies | Medium | Predicted |
| 10 | Review diff, open PR, refresh next horizon | Integration is delivered only with reviewable change set | No direct main mutation; report PR and unverified platform boundaries | PR/CI may reveal required follow-ups | High | Predicted |

## Execution notes

- Ordinary repository edits stay on `feat/bav-unified-defender`; do not merge or publish a release.
- No automatic file deletion, hidden execution, driver changes, network upload or process termination is introduced.
- An unknown, unsupported, cancelled, timed-out or budget-exhausted scan is **incomplete**, never clean.
- Honeypot/context/repository-assurance findings remain distinct from endpoint malware verdicts.
- Reforecast after each verified implementation step and record exact checks; never infer CI success from a pushed branch.

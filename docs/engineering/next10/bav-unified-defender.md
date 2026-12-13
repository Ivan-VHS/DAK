# BAV unified defender — NEXT-10

**Task:** Consolidate the existing Beelzebub AV scanner, bounded event intelligence, policy contracts and native authorization gate under one BAV product surface.
**Status:** Implementation staged on `feat/bav-unified-defender`; CI verification and review are pending. This forecast is evidence-led and does not imply a complete endpoint-protection platform.

## Known / Inferred / Unknown

- **Known:** `apps/beelzebub-av` is being built as one Java 21 JAR with a Quick Scanner, advanced multi-engine scanner (ClamAV INSTREAM, Ed25519-signed SHA-256 database/anti-rollback, optional YARA-X), WatchService, two quarantine modes, Context Review, audit chain and separate loopback Go event bridge.
- **Known:** `foundation/security.c` contains a bounded native event evaluator and capability authorization decision, extended with a dedicated default-deny BAV file-quarantine action and regression tests.
- **Known:** Beelzebul's 66 rules are a read-only repository assurance scanner, not an endpoint malware engine. Red Sparrow is a separate context-review policy.
- **Inferred:** The Java scanner is the product's primary present-day file-inspection runtime; native policy remains an advisory/authorization contract until a real kernel broker exists.
- **Unknown:** A maintained, authenticated malware indicator publisher/key set is not provisioned. Do not claim current vendor-grade signature coverage or activate unsigned feeds as trusted content.
- **Unknown:** Kernel filesystem interception, process blocking, memory scanning, boot scanning and system-wide network enforcement are not present in this branch.

## Ten-stage horizon

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Establish one BAV integration map and task manifest | Existing components span Java, Go, C and repository policy | Paths, ownership, trust boundaries and maturity recorded | Stale docs; reconcile with live source | High | Done |
| 2 | Harden Java scan completeness and resource budgets | Current CLI could exit clean despite skipped/failing files | Incomplete coverage has explicit report flags and exit code 2; file/total/time limits are bounded | Compatibility of report consumers; preserve v1 schema and add optional fields | High | Implemented; CI pending |
| 3 | Scan ZIP contents without extraction | User-facing AV coverage gap; archive input is untrusted | Bounded one-level ZIP entry streaming; EICAR test; nested/unsupported archives incomplete | Zip bombs and malformed streams; abort as incomplete | Medium | Implemented; CI pending |
| 4 | Make quarantine transitions transactional | Blob/metadata publication must not strand or overwrite user data | Temp metadata, file digest verification, rollback attempt, bounded metadata, no-clobber restore and corruption tests | Filesystem provider differences; preserve incomplete state on failure | High | Implemented; CI pending |
| 5 | Add native BAV quarantine authorization contract | Native gate had no file-quarantine-specific permission | Dedicated action/capability requires fresh evidence, valid policy, human approval, verified content, authorised target and malicious verdict | Not enforcement itself; broker is not wired | High | Implemented; CI pending |
| 6 | Reconcile event bridge with the scanner's evidence model | Go event pipeline is separate and should remain non-destructive | Architecture, workbench and docs preserve decoy telemetry as a distinct, non-actionable evidence channel | Privacy/provenance leakage; retain hash-only event persistence | High | Implemented; CI pending |
| 7 | Integrate BAV, Beelzebul and Red Sparrow through distinct modules | Existing names overlap but semantics differ | Architecture document and Swing Defender Map keep endpoint, honeypot, repository and context channels distinct | False-positive conflation; no automatic cross-promotion | High | Implemented product map; deeper APIs pending |
| 8 | Update CLI/report, UI and operator documentation | Existing status text understates the Java app and overstates demo UI | CLI exit status, JSON coverage, Swing incomplete state, Defender Map and maturity docs updated | Old clients; retain existing schema identifiers | Medium | Implemented; CI pending |
| 9 | Run Java, Go, C11 and schema/CI checks | Required proof across separate runtimes | CI jobs added for unified Java 21 app/core, Go bridge and strict C11; results must be observed before declaring pass | Hosted CI may expose compiler/runtime issues | Medium | Awaiting PR CI |
| 10 | Review diff, open PR, refresh next horizon | Integration is delivered only with reviewable change set | Draft PR #474 opened; main remains unchanged; CI and review must pass before release | PR/CI may reveal required follow-ups | High | In review |

## Execution notes

- Ordinary repository edits stay on `feat/bav-unified-defender`; do not merge or publish a release.
- No automatic file deletion, hidden execution, driver changes, network upload or process termination is introduced.
- An unknown, unsupported, cancelled, timed-out or budget-exhausted scan is **incomplete**, never clean.
- Honeypot/context/repository-assurance findings remain distinct from endpoint malware verdicts.
- Reforecast after each verified implementation step and record exact checks; never infer CI success from a pushed branch.

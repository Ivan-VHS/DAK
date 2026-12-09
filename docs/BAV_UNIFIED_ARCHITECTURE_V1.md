# BAV / Beelzebub AntiVirus — unified security architecture v1

**Product identity:** BAV (Beelzebub AntiVirus)  
**Integration owner:** DAK user space and DAK native security boundary  
**Status:** integrated foundation / partial endpoint-protection product  
**Canonical scanner:** `apps/beelzebub-av` (Java 17+)  
**Native policy anchor:** `foundation/security.c` + `foundation/security.h` (C11)

## 1. Product boundary

BAV is the single user-facing security product that coordinates specialised defensive components. It does not collapse their results into one undifferentiated “malware” score. Every signal retains its source, schema, coverage and trust level.

The product MUST remain local-first, offline-first for file scanning, privacy-preserving and explicit about uncertainty. It MUST NOT execute inspected content, silently delete files, upload samples, install or modify drivers, alter firmware, or claim enforcement that the current host does not provide.

## 2. Unified component map

| Component | Canonical source | Responsibility | Result channel | Current maturity |
|---|---|---|---|---|
| File Scanner | `apps/beelzebub-av/src/main/java/ai/duckos/beelzebub/ScannerEngine.java` | Recursive selected-path scanning, SHA-256, EICAR, bounded script heuristics, one-level ZIP member inspection | File findings + coverage state | Implemented foundation; partial format coverage |
| Signature Catalogue | `Support.java`, `src/main/resources/signatures.sha256` | Built-in and manually imported SHA-256 indicators | Exact-hash evidence | Implemented; bundled catalogue is intentionally empty and local imports are unsigned |
| Quarantine & Recovery | `Support.java` / `QuarantineService` | Explicit reversible isolation, private storage, metadata, hash checks, restore without overwrite | Quarantine transaction record | Implemented user-space workflow; native broker not wired |
| Live Guard | `Support.java` / `ScanWatcher` | WatchService on explicitly selected directories | Asynchronous file finding | Partial observation; not an OS-wide filter |
| Honeypot Event Bridge | `apps/beelzebub-av/bridge` | Local authenticated event ingestion, normalisation and redacted persistence | Honeypot telemetry | Optional bridge; decoy events are not confirmed host infection |
| Beelzebul Repository Audit | `tools/beelzebul.py`, `security/beelzebul.v1.json` | Read-only 66-rule repository/source/CI assurance | Repository audit report | Separate implemented specialist; not endpoint file scanning |
| Red Sparrow Context Review | `security/bav/defender-doctrine.v1.json`, `security/defense-context.v1.tsv`, `apps/beelzebub-av/src/main/java/ai/duckos/beelzebub/context/ContextClassifier.java` | Bounded Unicode-normalized whole-phrase context tagging for explicitly selected text | Context-only review tags | Java 17 runtime and bundled taxonomy implemented; semantic intent assessment remains human-led |
| Native Event Correlator | `foundation/security.c`, `foundation/security.h` | Bounded 128-event ring, file-change/entropy, LOLBin and credential signals, causal ancestry and risk recommendations | Advisory event evaluation | Implemented C11 core; live kernel sensors and enforcement remain gated |
| Native Capability Gate | `duckos_security_authorize` | Default-deny capability/approval predicate; includes dedicated file-quarantine action | Authorization decision | Implemented decision contract; it is not a kernel enforcement broker |
| DAK AppGuard / Sandbox Policies | `policy/specs/security/*.rpr`, `dak/security/predictive_guard.rpr`, `kernel/security.rpr` | Capability subsets, trust transitions, MAC, desktop/plugin admission and conservative predictive preflight | Policy decisions | Reaper contracts specified; privileged app broker and OS sandbox enforcement are not wired to BAV |
| Signed BAV Bundles | `schemas/bav-security-bundle.v1.schema.json` | Declarative detection-rule distribution contract | Versioned signed bundle | Schema specified; cryptographic verifier/trust store not implemented |

## 3. Result separation and promotion rules

A BAV screen may show the following channels together, but it MUST preserve their semantic separation:

1. **Malware evidence** — file hash matches, EICAR test detection, validated static rules or explainable heuristics. A heuristic is labelled `SUSPICIOUS`, not confirmed malware.
2. **Coverage state** — complete, incomplete, cancelled, timed out, budget exhausted, skipped or read failure. Incomplete coverage is never a clean verdict.
3. **Host behaviour** — trusted native event-source observations and bounded correlations. Honeypot telemetry remains tagged as decoy-originated evidence.
4. **Repository assurance** — Beelzebul's 66 rules report source-tree quality/security findings. It does not establish whether a host file is malware.
5. **Context review** — Red Sparrow's Java 17 whole-phrase classifier adds descriptive tags to explicitly selected text. A topic match, country, nationality, quote or benign contextual discussion cannot create a malware verdict, block an execution request or trigger quarantine.
6. **AppGuard state** — manifest admission, requested capability subset and sandbox readiness are policy checks. A result such as `sandbox-eligible` or `admit-policy-only` is not proof that a process is actually sandboxed.
7. **Action state** — recommendation, authorised request, broker acceptance and actual enforcement are distinct states. A recommendation must never be displayed as “blocked” or “isolated”.

No automatic cross-promotion is permitted between these channels. In particular, a honeypot event, repository audit warning or Red Sparrow context tag cannot independently create a malicious file verdict.

## 4. File scanning and resource budgets

The current Java worker performs bounded streaming inspection and does not execute scanned files. The scanner includes SHA-256 matching, EICAR recognition across read-buffer boundaries, conservative multi-token script heuristics and one-level ZIP member streaming without extraction to disk.

The current profile imposes explicit limits on per-file bytes, total bytes, elapsed time, directory depth, file count, archive count, ZIP entry count, per-entry expansion, total expanded bytes and expansion ratio. Nested archives and unsupported compressed/container formats are reported as incomplete. ZIP extraction is not performed.

Before and after inspection, the scanner checks file identity, size and modification time. It opens files without following symbolic links where the host provider supports `NOFOLLOW_LINKS`. An unsupported provider or a file mutation must fail visibly rather than be reported clean.

CLI contract:

- Exit code `0`: complete scan, no findings.
- Exit code `1`: complete scan, findings present.
- Exit code `2`: incomplete coverage, including cancellation, timeout, read failures, skipped/unsupported content or exhausted budgets.

A consumer must inspect the report's `coverage_complete`, `timed_out` and `budget_exceeded` values; it must not infer success from an empty findings array.

## 5. Quarantine and restoration

Quarantine remains an explicit user-approved operation. It is not automatic deletion or disinfection. Storage is separated from ordinary application data and is private on POSIX systems where supported. Metadata is bounded and versioned. File hashes are verified before restoration. Symlink paths and existing destinations are rejected. A failed quarantine transaction attempts to restore the source object.

The C11 gate now defines `DUCKOS_SECURITY_OP_FILE_QUARANTINE` and `DUCKOS_SECURITY_CAP_FILE_QUARANTINE`. The gate requires fresh evidence, valid policy, explicit human approval, verified content, an authorised target and a malicious verdict. This is an authorisation decision only. Java's local quarantine workflow is not yet wired to a privileged DAK broker, and no kernel file interception or process blocking is implied.

## 6. Threat-intelligence trust

The checked-in SHA-256 list is empty by design; no vendor malware corpus is bundled. Manual local indicator feeds are unsigned. They are local operator-supplied matching data, not authenticated publisher intelligence.

The `.bav` v1 schema describes Ed25519-signed declarative bundles and anti-rollback metadata, but schema validation is not signature verification. No bundle is trusted until a separately implemented verifier validates canonical payload, signer against a locally provisioned trust store, expiry, revocation, target compatibility and monotonic sequence. A bundle cannot add its own trusted key or execute embedded code.

## 7. Explicitly not implemented

The current branch does not establish:
- a kernel minifilter or complete file open/write interception;
- process execution blocking, process termination or memory scanning;
- network packet inspection or system-wide network isolation;
- boot-sector/UEFI/firmware scanning or secure-boot verification;
- kernel rootkit detection or exploit prevention;
- automatic disinfection or silent deletion;
- automatic signature updates, vendor reputation or an authenticated malware corpus;
- recursive arbitrary archive support;
- a production signed-bundle verifier, trust store, revocation service or anti-rollback store;
- a privileged kernel containment broker.

These remain separate engineering stages with their own platform-specific contracts, test evidence and user-consent boundaries. DAK AppGuard/Reaper policies and the generic Bubblewrap helper are not yet a privileged broker integrated with BAV; they remain explicit policy/launch components, not whole-host AV protection.

## 8. Verification gates

Every executable change is covered by:
- Java 17 compilation, file-scanner/quarantine tests and the packaged ContextClassifier self-test;
- C11 native security-gate tests (including negative authorization cases);
- Go bridge unit tests;
- schema validation and the existing Beelzebul/Red Sparrow suites where applicable;
- CI execution on the PR branch.

The exact command results and supported runtime profile must be recorded. A build or test pass proves only the exercised code and fixtures, not whole-host antivirus effectiveness.

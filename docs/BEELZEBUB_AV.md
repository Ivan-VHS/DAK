# BAV / Beelzebub AntiVirus — DAK security application

**Runtime:** unified Java 21+ / Swing and CLI  
**Integration:** DAK user space, optional Go honeypot event bridge, C11 authorization core  
**Status:** integrated user-space foundation; endpoint coverage remains partial  
**Visual language:** DAK Mora black / white / yellow

## Product boundary

BAV is the single operator-facing product for local and advanced multi-engine file inspection, archive inspection, quick/encrypted quarantine, selected-directory observation, context review, signed local hash intelligence, audit verification and optional honeypot telemetry. Components share one workbench and product architecture, but retain separate result channels and trust levels.

BAV is not the similarly named Go honeypot/deception runtime. The Go component is only an optional event bridge. Nor is BAV the operating system's privileged security broker: the Java app is unprivileged user space, and C11/Reaper decisions do not imply a running kernel filter or enforcement daemon.

## Workbench pages

- **Overview** — scanner state, counts, activity and selected target.
- **Quick Scanner** — operator-selected directory scan with limited local SHA-256/EICAR/script heuristics.
- **Multi-Engine** — ClamAV INSTREAM, detached Ed25519-signed SHA-256 database with anti-rollback, optional YARA-X, encrypted quarantine and audit verification.
- **Live Guard** — start/stop WatchService observation on the selected directory.
- **Quarantine** — list quarantined objects and restore only after hash verification, with no overwrite of an existing destination.
- **Signatures** — import a local SHA-256 feed; imports are not authenticated publisher intelligence.
- **Defender Map** — shows each integrated component and its actual maturity.
- **Context Review** — explicitly selected local text/source files get descriptive context tags from the packaged dictionary. It is not a malware scanner.
- **Honeypot Intel** — displays locally persisted, normalized decoy telemetry; events do not trigger file quarantine.

## Integrated implementation map

~~~text
BAV / Beelzebub AntiVirus
├── One Java 21 user-space application JAR
│   ├── ScannerEngine
│   │   ├── bounded recursive file walk
│   │   ├── streaming SHA-256 + local indicator matching
│   │   ├── EICAR test-string detection
│   │   ├── conservative script heuristics
│   │   └── one-level ZIP entry inspection without extraction
│   ├── QuarantineService
│   │   ├── explicit user approval
│   │   ├── private storage + bounded metadata
│   │   ├── digest verification + rollback attempt
│   │   └── restore collision and tamper checks
│   ├── ScanWatcher
│   │   └── selected-directory WatchService
│   ├── ContextClassifier
│   │   └── local UTF-8 taxonomy, NFKC + whole-phrase matching
│   └── Swing workbench / CLI / JSON report
├── Go Event Bridge (optional)
│   └── authenticated loopback event ingestion + redacted NDJSON
├── Beelzebul (separate specialist)
│   └── 66-rule read-only repository/source/CI assurance
├── Red Sparrow context policy
│   └── category tags only; human interpretation, no malware verdict
├── Reaper / DAK AppGuard policy contracts
│   └── capabilities, trust, MAC, desktop/plugin admission, predictive guard
└── C11 security foundation
    ├── bounded event ring + advisory correlations
    └── default-deny file-quarantine authorization predicate
~~~

## Build and use

From the repository root:

~~~sh
cd apps/beelzebub-av
./build.sh
java -jar build/beelzebub-av.jar
java -jar build/beelzebub-av.jar advanced version
java -jar build/beelzebub-av.jar advanced scan TARGET --clam-port 3310 --json
./test.sh
~~~

The build reconstructs the checksum-pinned advanced Java core from security/beelzebub-av-source.parts and compiles it together with BAV into one Java 21 JAR. The application is a separate unprivileged process; it does not embed a JVM into the DAK Python CLI. The optional Go bridge runs as a second unprivileged local process and has no authority over Java quarantine.

The existing native entry points and adapter are retained. Their Python/command boundaries remain independent of the Java implementation.

## Scan report and result semantics

The report follows schemas/beelzebub.scan-report.v1.schema.json and includes target, file/byte counts, findings, skipped content, read failures, cancellation, timeout, budget exhaustion and coverage_complete.

Quick Scanner: 0 means complete traversal with no matches in its limited unsigned local ruleset (not a vendor-grade clean verdict); 1 means local findings; 2 means incomplete coverage.

Advanced Multi-Engine: 0 means CLEAN only when the signed database is valid and required ClamAV (plus any configured YARA-X) completes without a match; 2 means MALICIOUS; 3 means INDETERMINATE (missing/invalid/expired/rolled-back database, unavailable engine, malformed output, timeout or audit failure); 64 means invalid invocation/configuration.

An empty findings array with coverage_complete=false is never a clean verdict.

The current scanner inspects ordinary files and ZIP entries one level deep. It uses explicit limits for per-file and total bytes, elapsed time, depth, files, archives, ZIP entry count, per-entry expanded bytes, total expanded bytes and expansion ratio. Nested archives and unsupported compressed/container formats are incomplete. ZIP members are never extracted to disk.

BAV excludes its own quarantine store from ordinary scans. If that store is encountered inside a larger selected tree, the omission affects coverage status; selecting the quarantine store itself is rejected.

## Separate evidence channels

| Channel | Meaning | May independently quarantine? |
|---|---|---|
| Signed SHA-256 feed | Exact match against operator-provisioned Ed25519-authenticated database | No; explicit response approval is still required |
| Quick SHA-256 / EICAR | Limited local indicator or test-string evidence | No automatic action |
| ClamAV INSTREAM | Local engine verdict over stable snapshot | No automatic action |
| YARA-X | Local rule match over stable snapshot | No automatic action |
| EICAR | Standard antivirus test string | No automatic action |
| Script heuristic | Conservative suspicious-token heuristic; labelled SUSPICIOUS | No |
| Context Review | Descriptive taxonomy match in selected text | Never |
| Honeypot event | Activity against a decoy service | Never |
| Beelzebul report | Repository/source/CI assurance finding | Never |
| C11 host-risk signal | Advisory event/risk evaluation | Not without independent malicious evidence and a real broker |
| Native authorization decision | Capability predicate says a specific request meets its contract | It is not enforcement |

Context tags, honeypot signals and repository assurance cannot be promoted to malware verdicts. A topic match does not infer intent. An advisory recommendation does not mean a file or process was blocked.

## Quarantine transaction

Quarantine is an explicit reversible move, not automatic deletion or disinfection. The Java service validates ordinary-file/no-symlink inputs, writes bounded versioned metadata, moves the object into the local quarantine store, verifies the stored digest and attempts to restore the source if publication fails. Restore validates ID, metadata, digest and destination path, refuses symlink parents and existing destinations, rechecks the restored digest and retains recoverable state if verification fails.

The C11 security gate defines a separate file-quarantine operation and capability. It requires fresh evidence, valid policy, verified content, an authorized target, a malicious verdict and explicit human approval. This is an authorization predicate only; Java quarantine is not yet wired to a privileged DAK broker.

## Local data and honeypot telemetry

The Java app uses the local DAK Beelzebub AV data directory for signatures, quarantine and events. On POSIX, the quarantine directory and files receive owner-only permissions where supported.

The optional Go Event Bridge listens on loopback, authenticates event senders and stores a restricted, normalized event model. Raw commands, passwords, cookies, request headers and request bodies are not persisted. Honeypot telemetry is evidence about activity directed at a decoy, not proof of an infected host file. It never triggers quarantine.

The upstream Beelzebub Go runtime currently requires the explicit event-forwarder patch in apps/beelzebub-av/upstream/beelzebub-v3/; this patch must be applied and revalidated against the intended upstream checkout. The bridge is not described as active unless the Go runtime is separately configured and started.

## Maturity and unimplemented protection

The following are not implemented as an active BAV endpoint-protection boundary:

- system-wide filesystem interception or a kernel minifilter;
- process execution blocking/termination or process-memory scanning;
- network packet inspection or system-wide network isolation;
- boot, UEFI, firmware or kernel rootkit scanning;
- automatic disinfection, silent deletion or automatic signature updates;
- a bundled vendor malware corpus, default trusted publisher key or automatically provisioned signed feed;
- .bav declarative bundle activation verifier, publisher trust store and revocation service (separate from the implemented signed SHA-256 feed verifier);
- a privileged BAV broker wiring Java actions to kernel enforcement;
- active kernel sensors delivering trusted events to the C11 evaluator;
- process sandbox enforcement based on the DAK AppGuard/Reaper policy contracts.

The Quick Scanner's bundled SHA-256 list is intentionally empty and manual imports are unsigned. The advanced engine verifies an operator-provisioned detached Ed25519-signed hash database and rejects stale/rolled-back versions; no publisher key or feed is included. The .bav schema alone is not a cryptographic verifier. Reaper policy results such as admission or sandbox eligibility are policy decisions, not proof of OS-enforced isolation.

## Verification

apps/beelzebub-av/test.sh reconstructs the pinned source bundle, builds the unified Java 21 JAR, runs file scanner and quarantine regression cases, compiles the ContextClassifier tests and checks all context categories, whole-phrase boundaries, bounds and the packaged taxonomy. The GitHub Actions workflow separately runs Java 21 unified-app/core tests, Go bridge tests and strict C11 authorization tests.

A passing suite proves only the exercised fixtures and contracts. It is not a guarantee of malware-free status or complete host protection.

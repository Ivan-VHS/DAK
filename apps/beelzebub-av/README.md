# BAV / Beelzebub AntiVirus

BAV is DAK's local-first user-space security application. The canonical implementation is a standalone Java 17+ scanner and Swing workbench. It brings file inspection, bounded archive analysis, reversible quarantine, selected-folder observation, context review and local honeypot telemetry into one product surface while preserving separate evidence channels.

The Java application is not the similarly named Go honeypot runtime. The Go component is an optional event bridge and is not the file scanner.

## Build and run

```sh
./build.sh
java -jar build/beelzebub-av.jar
java -jar build/beelzebub-av.jar --scan "$HOME/Downloads"
./test.sh
```

The build uses the JDK 17 toolchain only; no third-party Java runtime libraries are required. The Swing workbench uses the DAK Mora visual language. Available pages are Overview, Scanner, Live Guard, Quarantine, Signatures, Defender Map, Context Review and Honeypot Intel.

## Integrated components

- **File Scanner:** recursive on-demand scanning of an operator-selected directory; streaming SHA-256; EICAR test-string detection; conservative multi-token script heuristics.
- **Archive Inspector:** one-level ZIP entry streaming without extraction to disk. Entry count, expanded bytes, per-entry size and expansion ratio are bounded. Nested archives, unsupported archive formats and resource exhaustion are reported as incomplete.
- **Signature Catalogue:** exact SHA-256 matching against local indicators. The built-in corpus is intentionally empty. Local imported feeds are unsigned and are not authenticated publisher intelligence.
- **Quarantine / Recovery:** explicit user-approved isolation, private storage where supported, versioned bounded metadata, SHA-256 validation, rollback attempt and restore without overwriting existing files. It does not delete or disinfect.
- **Live Guard:** Java WatchService observation for explicitly selected directories. It is not a kernel filter and may miss transient events or changes outside watched trees.
- **Context Review:** bounded Java 17 NFKC whole-phrase classifier, loaded from the packaged `defense-context.v1.tsv`. It works on an explicitly selected text/source file and emits descriptive category/term tags only. It does not infer intent or create malware verdicts.
- **Honeypot Intel:** optional local Go event bridge with authenticated loopback ingestion and redacted event persistence. Honeypot events are decoy telemetry, not proof of host compromise, and never trigger quarantine.
- **Beelzebul 66-rule audit:** repository/source assurance remains a separate read-only specialist; it is not relabelled as endpoint malware detection.
- **DAK AppGuard / Reaper policies:** capability, trust, MAC, desktop/plugin admission and predictive-guard contracts are represented in the Defender Map. They are policy definitions; no privileged app sandbox or BAV broker is wired.
- **Native security core:** C11 bounded event/risk evaluation and a default-deny file-quarantine authorization predicate are present. The predicate requires fresh evidence, valid policy, verified content, authorised target, explicit human approval and a malicious verdict. It is an authorization contract, not a kernel enforcement service.

## Scan coverage contract

The scanner applies explicit limits for file bytes, total bytes, elapsed time, recursion depth, file count, archive count, ZIP entry count and archive expansion.

CLI exit codes:

- `0`: complete scan with no findings.
- `1`: complete scan with one or more findings.
- `2`: incomplete coverage, including skipped or unsupported content, cancellation, timeout, read failures or exhausted budgets.

JSON reports expose `timed_out`, `budget_exceeded` and `coverage_complete`. A missing finding is not evidence of a clean scan when coverage is incomplete. BAV's quarantine directory is excluded from ordinary scanning and is not silently counted as inspected content.

## Local data and privacy

Data is stored under `%LOCALAPPDATA%/DAK/BeelzebubAV` on Windows, or `$XDG_DATA_HOME/dak/beelzebub-av` (default `~/.local/share/dak/beelzebub-av`) on Linux/macOS.

File scanning and Context Review run locally. The app does not automatically upload samples or fetch signatures. The optional event bridge listens only on loopback, authenticates senders and stores a restricted, normalized event model.

## Important coverage limits

BAV is a user-space scanner foundation, not a complete endpoint-protection platform. It does not currently provide a kernel minifilter, system-wide file interception, process execution blocking, process termination, process-memory scanning, network packet inspection, boot/UEFI/firmware scanning, kernel rootkit detection or system-wide network isolation.

The checked-in SHA-256 catalogue contains no third-party malware corpus. Imported feeds are unsigned. The `.bav` schema describes a signed bundle format, but a production signature verifier, trusted publisher store, revocation and anti-rollback activation are not implemented. The native C11 event/risk evaluator has no live kernel sensor or privileged broker connected to the Java application. Do not interpret policy recommendations as actions already enforced by the operating system.

## Verification

Run `./test.sh` with JDK 17 or newer. It compiles the application and runs the Java self-test for EICAR (including a ZIP member), unsupported and nested archive coverage, SHA-256 feed import, script heuristics, symlink rejection, quarantine integrity, restore collision and tampering. It then compiles and runs the ContextClassifier self-test for all taxonomy categories, ordinary-text non-matches, whole-phrase boundaries, size limits and packaged catalogue loading. The script also compares the packaged taxonomy with the canonical repository copy when both are present.

The CI workflow separately runs Java 17, Go bridge and strict C11 authorization tests. A CI pass proves only the exercised tests; it does not prove complete host protection.

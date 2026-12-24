# BAV — DAK Security Suite

BAV is DAK's local-first user-space security application. The canonical implementation is a unified Java 21+ scanner and Swing workbench. The build verifies and reconstructs the checksum-pinned advanced engine bundle, then compiles it together with the BAV application sources into one JAR. It brings file inspection, bounded archive analysis, reversible quarantine, selected-folder observation, context review and local honeypot telemetry into one product surface while preserving separate evidence channels.

The optional Go component is a separate honeypot event bridge, not the file scanner.

## Build and run

```sh
./build.sh
java -jar build/beelzebub-av.jar
java -jar build/beelzebub-av.jar --scan "$HOME/Downloads"
java -jar build/beelzebub-av.jar --version
java -jar build/beelzebub-av.jar --help
java -jar build/beelzebub-av.jar --import-signatures ./trusted-feed.txt
java -jar build/beelzebub-av.jar --quarantine ./suspicious-file.bin
java -jar build/beelzebub-av.jar --quarantine-list
java -jar build/beelzebub-av.jar --restore <quarantine-uuid>
java -jar build/beelzebub-av.jar advanced version
java -jar build/beelzebub-av.jar advanced scan "$HOME/Downloads" --clam-port 3310 --json
./test.sh
```

The build targets JDK 21 and uses no third-party Java runtime libraries in the scan hot path. The native desktop workbench is built with Java 21 Swing (no HTML, WebView or browser rendering) and uses the DAK Mora black / white / yellow palette. Pages are Overview, Modules (13), Scanner, Live Guard, Quarantine, Signatures and Honeypot Intel. The 13-module screen exposes a detail panel for every capability and explicit readiness states: available, limited, advisory-only or not implemented. Only implemented modules link to an executable workflow.

## Windows executable package

The CI Windows package job builds a portable app-image containing `BeelzebubAV.exe` (GUI) and `BAVCLI.exe` (console) with a bundled JRE. It executes `BAVCLI.exe --version`, `--help` and `--self-test` before creating the ZIP artifact. The output is a ZIP app-image; it is not an MSI installer.

## Native 13-module center\n\nThe module catalog deliberately separates current functionality from roadmap items:\n\n| Module | State | Current boundary |\n|---|---|---|\n| On-demand scan | Available | Local user-space scan with bounded coverage and local indicators |\n| Real-time shield | Limited | WatchService for explicitly selected directories; no kernel file filter |\n| Behavioral analysis | Advisory-only | C11 risk/authorization contract; no automatic enforcement |\n| Quarantine / restore | Available | Explicit operator action, integrity checks and collision-safe restore |\n| Web / anti-phishing | Not implemented | No active DNS/HTTP or browser filtering adapter |\n| Mail / attachments | Not implemented | No mail-client or transport integration |\n| USB control | Not implemented | No system device-control adapter |\n| Signature updates | Limited | Manual local indicator import; trusted automatic bundle activation is pending |\n| Anti-rootkit / integrity | Not implemented | No kernel or boot-chain sensor |\n| Quiet / game mode | Not implemented | No system workload scheduler integration |\n| Sandbox | Not implemented | No verified process/container isolation |\n| Anti-ransomware | Not implemented | No system-wide behavioral sensor or rollback enforcement |\n| Startup control | Not implemented | No autostart/service/task monitor |\n\nThe UI never labels advisory or roadmap-only modules as active protection.\n\n## Integrated components

- **Quick File Scanner:** recursive on-demand scan with local SHA-256 list, EICAR test-string detection and conservative script heuristics. This local/unsigned profile may report no local matches, but it never claims vendor-grade `CLEAN` status.
- **Quick Archive Inspector:** one-level ZIP entry streaming without extraction to disk. Entry count, expanded bytes, per-entry size and expansion ratio are bounded. Nested archives, unsupported archive formats and resource exhaustion are reported as incomplete.
- **Advanced Multi-Engine:** scans one immutable private snapshot with ClamAV INSTREAM and the signed SHA-256 database; optional YARA-X inspects the same snapshot. A missing/expired/rolled-back feed, unavailable ClamAV, timeout or malformed engine output produces `INDETERMINATE`, never `CLEAN`. ClamAV must be reachable on loopback (default TCP port 3310). YARA-X and its ruleset are operator-installed local files; there is no auto-download.
- **Quick Signature Catalogue:** exact SHA-256 matching against manually imported local indicators. The built-in quick-list corpus is intentionally empty; these imports are unsigned and are not authenticated publisher intelligence.
- **Signed Threat Intelligence:** the advanced core verifies a detached Ed25519 signature over the SHA-256 database, checks expiry and version bounds, and maintains a local anti-rollback high-water mark. The operator must provision a trusted public key and signed feed; no key or third-party feed is bundled.
- **Quick Quarantine / Recovery:** explicit user-approved move into chunked AES-256-GCM encrypted storage (BAVQ2, independently authenticated 64 KiB records), digest/path-bound restore, tamper rejection and no-overwrite recovery. The encrypted original is deleted only after the encrypted blob and metadata are committed and the source is revalidated; a failed transaction rolls back or retains evidence.
- **Advanced Encrypted Evidence Store:** the multi-engine path retains an encrypted snapshot for engine inspection and audit; the original is not modified by that analysis flow. Its owner-managed key is provisioned separately with `java -jar build/beelzebub-av.jar advanced keygen --output /secure/path/bav.key`.
- **Live Guard:** Java WatchService observation for explicitly selected directories. It is not a kernel filter and may miss transient events or changes outside watched trees.
- **Context Review:** bounded Java 21 NFKC whole-phrase classifier, loaded from the packaged `defense-context.v1.tsv`. It works on an explicitly selected text/source file and emits descriptive category/term tags only. It does not infer intent or create malware verdicts.
- **Honeypot Intel:** optional local Go event bridge with authenticated loopback ingestion and redacted event persistence. Honeypot events are decoy telemetry, not proof of host compromise, and never trigger quarantine.
- **Beelzebul 66-rule audit:** repository/source assurance remains a separate read-only specialist; it is not relabelled as endpoint malware detection.
- **DAK AppGuard / Reaper policies:** capability, trust, MAC, desktop/plugin admission and predictive-guard contracts are represented in the Defender Map. They are policy definitions; no privileged app sandbox or BAV broker is wired.
- **Native security core:** C11 bounded event/risk evaluation and a default-deny file-quarantine authorization predicate are present. The predicate requires fresh evidence, valid policy, verified content, authorised target, explicit human approval and a malicious verdict. It is an authorization contract, not a kernel enforcement service.
- **Audit:** append-only local SHA-256 hash-chain events and `advanced audit-verify` detect record changes/reordering. Local hash chaining is not remote tamper-proofing; a privileged attacker able to replace the complete local state can reset it.

## Scan coverage contract

The scanner applies explicit limits for file bytes, total bytes, elapsed time, recursion depth, file count, archive count, ZIP entry count and archive expansion.

Quick Scanner CLI exit codes:

- `0`: complete traversal with no matches in the limited local ruleset (not a vendor-grade clean verdict).
- `1`: one or more local findings.
- `2`: incomplete coverage, including skipped or unsupported content, cancellation, timeout, read failures or exhausted budgets.

Advanced Multi-Engine exit codes:

- `0`: `CLEAN` only when the signed database is valid and every required configured engine completes without a match.
- `2`: `MALICIOUS` when any engine finds a threat.
- `3`: `INDETERMINATE` for missing/invalid signed intelligence, unavailable required ClamAV, malformed output, timeout, or audit failure.
- `64`: invalid invocation or configuration.

JSON reports expose `timed_out`, `budget_exceeded` and `coverage_complete`. A missing finding is not evidence of a clean scan when coverage is incomplete. BAV's quarantine directory is excluded from ordinary scanning and is not silently counted as inspected content.

## Local data and privacy

Data is stored under `%LOCALAPPDATA%/DAK/BAV` on Windows, or `$XDG_DATA_HOME/dak/bav` (default `~/.local/share/dak/bav`) on Linux/macOS. Set `BAV_DATA_DIR` or the `dak.bav.data` system property to use an isolated data directory for tests or portable deployments.

File scanning and Context Review run locally. The app does not automatically upload samples or fetch signatures. The optional event bridge listens only on loopback, authenticates senders and stores a restricted, normalized event model.

## Important coverage limits

BAV is a user-space scanner foundation, not a complete endpoint-protection platform. It does not currently provide a kernel minifilter, system-wide file interception, process execution blocking, process termination, process-memory scanning, network packet inspection, boot/UEFI/firmware scanning, kernel rootkit detection or system-wide network isolation.

The quick-scan SHA-256 catalogue contains no third-party malware corpus, and quick imports are unsigned. The advanced engine's Ed25519 verifier and local anti-rollback ledger validate an operator-provisioned feed; this does not provision a trusted publisher or provide revocation service automatically. The `.bav` schema remains a separate declarative bundle contract. The native C11 event/risk evaluator has no live kernel sensor or privileged broker connected to the Java application. Do not interpret policy recommendations as actions already enforced by the operating system.

## Verification

Run `./test.sh` with JDK 21 or newer. It compiles the application, runs the quick scanner self-test, verifies CLI `--version`/`--help`, performs a persistent signature-import-to-scan round trip, and quarantines/lists/restores a file through the same CLI. The Java regression suite covers streaming byte signatures across a 64 KiB boundary, malformed/high-entropy PE fixtures, chunked AES-256-GCM quarantine, multi-chunk restore, collision refusal, ciphertext tampering and restore-path tampering. The ContextClassifier tests cover the packaged taxonomy and boundary cases. The POSIX permission probe in the advanced security self-test runs on Linux; Windows CI skips only that POSIX-specific probe and still compiles the full source tree and runs the cross-platform scanner/quarantine/CLI tests.

The CI workflow separately runs Java 21 integrated application/source-bundle tests, Go bridge tests and strict C11 authorization tests. A CI pass proves only the exercised tests; it does not prove complete host protection.

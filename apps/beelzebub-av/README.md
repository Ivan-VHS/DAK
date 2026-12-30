# BAV — DAK Security Suite

BAV is DAK's local-first user-space security application. The canonical implementation is a unified Java 21+ scanner and Swing workbench. The build verifies and reconstructs the checksum-pinned advanced engine bundle, then compiles it together with the BAV application sources into one JAR. It brings file inspection, bounded archive analysis, reversible quarantine, selected-folder observation, context review, local honeypot telemetry and an explicitly operated Linux nftables firewall adapter into one product surface while preserving separate evidence channels.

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

## Portable application packages

- **Windows x64:** CI builds a portable app-image containing `BeelzebubAV.exe` (GUI) and `BAVCLI.exe` (console) with a bundled Java 21 runtime. It executes the packaged CLI's `--version`, `--help` and `--self-test` before publishing `BeelzebubAV-Windows-x64.zip`. This is a ZIP app-image, not an MSI installer.
- **Linux x64:** CI builds a `jpackage` app-image with a bundled Java 21 runtime, wraps the same launcher as `bin/BAVCLI`, runs the packaged `--version`, `--help` and `--self-test` checks, then publishes `BeelzebubAV-Linux-x64.tar.gz`.
- Both packages are portable user-space applications. Neither is a DAK OS installer or a bootable DAK image; the DAK-native package manager and full network-device datapath are not available yet. The Linux host firewall requires host `nftables` and explicit authorization.

## Quiet-defense decision layer

BAV remains the single unified antivirus application. The quiet-defense layer adds an explainable response decision without creating a second scanner or privileged Java daemon. Its Java decision mirror is exercised by the CLI scan report; the Reaper contract is at [DAK/security/bav_guard.rpr](../../DAK/security/bav_guard.rpr), with the full trust boundary documented in [BAV quiet-defense policy v1](../../docs/BAV_QUIET_DEFENSE_POLICY_V1.md).

A complete scan with no local match is reported as `NO_LOCAL_MATCH`, never as an unconditional clean verdict. Incomplete coverage, heuristics and unsigned local indicators require review. EICAR is kept as a test signal. Quarantine readiness requires fresh confirmed evidence, an explicit operator request and approval, and a separately granted capability. The Java policy only reports readiness; it never moves or deletes a file. Kernel file interception and process-execution blocking remain unimplemented.

## Native 13-module center\n\nThe module catalog deliberately separates current functionality from roadmap items:\n\n| Module | State | Current boundary |\n|---|---|---|\n| On-demand scan | Available | Local user-space scan with bounded coverage and local indicators |\n| Real-time shield | Limited | WatchService for explicitly selected directories; no kernel file filter |\n| Behavioral analysis | Advisory-only | C11 risk/authorization contract; no automatic enforcement |\n| Quarantine / restore | Available | Explicit operator action, integrity checks and collision-safe restore |\n| Web / anti-phishing | Not implemented | No active DNS/HTTP or browser filtering adapter |\n| Mail / attachments | Not implemented | No mail-client or transport integration |\n| USB control | Not implemented | No system device-control adapter |\n| Signature updates | Limited | Manual local indicator import; trusted automatic bundle activation is pending |\n| Anti-rootkit / integrity | Not implemented | No kernel or boot-chain sensor |\n| Quiet / game mode | Not implemented | No system workload scheduler integration |\n| Sandbox | Not implemented | No verified process/container isolation |\n| Anti-ransomware | Not implemented | No system-wide behavioral sensor or rollback enforcement |\n| Startup control | Not implemented | No autostart/service/task monitor |\n\nThe UI never labels advisory or roadmap-only modules as active protection.\n\n## Integrated components

- **Quick File Scanner:** recursive on-demand scan with local SHA-256 list, EICAR test-string detection and conservative script heuristics. This local/unsigned profile may report no local matches, but it never claims vendor-grade `CLEAN` status.
- **Quick Archive Inspector:** one-level ZIP entry streaming without extraction to disk. Entry count, expanded bytes, per-entry size and expansion ratio are bounded. Nested archives, unsupported archive formats and resource exhaustion are reported as incomplete.
- **Advanced Multi-Engine:** scans one immutable private snapshot with ClamAV INSTREAM and the signed SHA-256 database; optional YARA-X inspects the same snapshot. A missing/expired/rolled-back feed, unavailable ClamAV, timeout or malformed engine output produces `INDETERMINATE`, never `CLEAN`. ClamAV must be reachable on loopback (default TCP port 3310). YARA-X and its ruleset are operator-installed local files; there is no auto-download.
- **Quick Signature Catalogue:** exact SHA-256 matching against manually imported local indicators. The built-in quick-list corpus is intentionally empty; these imports are unsigned and are not authenticated publisher intelligence.
- **Signed Threat Intelligence:** the advanced core verifies a detached Ed25519 signature over the SHA-256 database, checks expiry and version bounds, and maintains a local anti-rollback high-water mark. The operator must provision a trusted public key and signed feed; no key or third-party feed is bundled.
- **Quick Quarantine / Recovery:** explicit user-approved move into chunked AES-256-GCM encrypted storage (BAVQ2, independently authenticated 64 KiB records), digest/path-bound restore, tamper rejection and no-overwrite recovery. The encrypted original is deleted only after the encrypted blob and metadata are committed and the source is revalidated; a failed transaction rolls back or retains evidence.
- **Advanced Encrypted Evidence Store:** the multi-engine path retains an encrypted snapshot for engine inspection and audit; the original is not modified by that analysis flow. Its owner-managed key is provisioned separately with `java -jar build/beelzebub-av.jar advanced keygen --output /secure/path/bav.key`.
- **Live Guard:** Java WatchService observation for explicitly selected directories. It is not a kernel filter and may miss transient events or changes outside watched trees.
- **Network Defender / Firewall:** local policy editor plus an optional Linux `nftables` host adapter. It owns only `inet dak_bav_guard`, blocks operator-selected IP addresses and TCP/UDP destination ports, keeps base-chain policy `ACCEPT`, and requires explicit authorization and confirmation. This host adapter is not a native DAK kernel firewall or per-process network broker; see [BAV Firewall Adapter v1](../../docs/BAV_FIREWALL_ADAPTER_V1.md).
- **Context Review:** bounded Java 21 NFKC whole-phrase classifier, loaded from the packaged `defense-context.v1.tsv`. It works on an explicitly selected text/source file and emits descriptive category/term tags only. It does not infer intent or create malware verdicts.
- **Honeypot Intel:** optional local Go event bridge with authenticated loopback ingestion and redacted event persistence. Honeypot events are decoy telemetry, not proof of host compromise, and never trigger quarantine.
- **Beelzebul 66-rule audit:** repository/source assurance remains a separate read-only specialist; it is not relabelled as endpoint malware detection.
- **DAK AppGuard / Reaper policies:** capability, trust, MAC, desktop/plugin admission and predictive-guard contracts are represented in the Defender Map. They are policy definitions; no privileged app sandbox or BAV broker is wired.
- **Native security core:** C11 bounded event/risk evaluation and a default-deny file-quarantine authorization predicate are present. The predicate requires fresh evidence, valid policy, completed scan coverage, verified content, authorised target, explicit human approval and a malicious verdict. Partial, timed-out or budget-limited scans cannot authorize file quarantine. This is an authorization contract, not a kernel enforcement service.
- **Audit:** append-only local SHA-256 hash-chain events and `advanced audit-verify` detect record changes/reordering. Local hash chaining is not remote tamper-proofing; a privileged attacker able to replace the complete local state can reset it.

## Scan coverage contract

The quick scanner applies concrete limits: 1 GiB per file, 4 GiB total bytes read, 100,000 completely scanned files, 200,000 visited files/directories, recursion depth 64 and 10 minutes wall-clock time. Files above the per-file limit are skipped; when a global limit is reached, the scan stops or skips further files as appropriate and reports the coverage as incomplete. File reads use a no-follow channel and compare file identity, size and modified time before and after inspection so a path swap or in-place modification is not silently treated as a completed scan.

Quick Scanner CLI exit codes:

- `0`: complete traversal with no matches in the limited local ruleset (not a vendor-grade clean verdict).
- `1`: one or more local findings.
- `2`: incomplete coverage, including skipped or unsupported content, cancellation, timeout, read failures or exhausted budgets.

The CLI JSON includes `timed_out`, `budget_exceeded` and `coverage_complete`. The desktop workbench also displays `INCOMPLETE` rather than `CLEAN` whenever an object was skipped, a read failed, the scan was cancelled, or a budget expired.

Advanced Multi-Engine exit codes:

- `0`: `CLEAN` only when the signed database is valid and every required configured engine completes without a match.
- `2`: `MALICIOUS` when any engine finds a threat.
- `3`: `INDETERMINATE` for missing/invalid signed intelligence, unavailable required ClamAV, malformed output, timeout, or audit failure.
- `64`: invalid invocation or configuration.

JSON reports expose `timed_out`, `budget_exceeded` and `coverage_complete`. A missing finding is not evidence of a clean scan when coverage is incomplete. BAV's quarantine directory is excluded from ordinary scanning and is not silently counted as inspected content.

## Large signature intelligence pipeline

The optional provider-ingestion and shard-building tools live in [tools/signature-intelligence](tools/signature-intelligence/README.md). They import MalwareBazaar SHA-256 metadata only (no malware samples), preserve provenance, deduplicate through a disk-backed index and emit compressed hash-prefix shards. MalwareBazaar API access requires an operator-provisioned Auth-Key; commercial/for-profit use may require enhanced access under the provider's terms.

The packer output is explicitly unsigned. It is not an activated trusted database, and the current Swing scanner does not load compressed shards directly. Its in-memory SignatureCatalog is capped at 250,000 indicators and a 32 MiB feed file. Terabyte-scale scanning requires a dedicated file-backed or memory-mapped index, shard activation and BAV Ed25519 signing/verification integration. Do not bypass current limits by repeatedly importing split feeds.

GitHub stores only the tools, schemas and small manifests. Multi-terabyte data packs require an operator-provisioned object-storage bucket or dedicated mirror; this repository change does not upload a data archive or provision such storage.

## Local data and privacy

Data is stored under `%LOCALAPPDATA%/DAK/BAV` on Windows, or `$XDG_DATA_HOME/dak/bav` (default `~/.local/share/dak/bav`) on Linux/macOS. Set `BAV_DATA_DIR` or the `dak.bav.data` system property to use an isolated data directory for tests or portable deployments.

File scanning and Context Review run locally. The app does not automatically upload samples or fetch signatures. The optional event bridge listens only on loopback, authenticates senders and stores a restricted, normalized event model.

## Important coverage limits

BAV is a user-space security foundation, not a complete endpoint-protection platform. It does not currently provide a DAK-native kernel minifilter, system-wide file interception, process execution blocking, process termination, process-memory scanning, payload/deep-packet inspection, boot/UEFI/firmware scanning, kernel rootkit detection, per-process network attribution or DAK-wide network isolation. DAK now contains a native IPv4 firewall policy core and UDP socket ingress/egress hooks, but no operational network adapter driver, TCP socket enforcement, IPv6 path or BAV-to-kernel capability-authorized policy broker. The optional Linux nftables adapter filters only the exact IP addresses and TCP/UDP destination ports the operator adds to its separately owned host table; it remains separate from the native policy core.

The quick-scan SHA-256 catalogue contains no third-party malware corpus, and quick imports are unsigned. The advanced engine's Ed25519 verifier and local anti-rollback ledger validate an operator-provisioned feed; this does not provision a trusted publisher or provide revocation service automatically. The `.bav` schema remains a separate declarative bundle contract. The native C11 event/risk evaluator has no live kernel sensor or privileged broker connected to the Java application. Do not interpret policy recommendations as actions already enforced by the operating system.

## Verification

Run `./test.sh` with JDK 21 or newer. It compiles the application, runs the quick scanner self-test, verifies CLI `--version`/`--help`, performs a persistent signature-import-to-scan round trip, and quarantines/lists/restores a file through the same CLI. The Java regression suite covers streaming byte signatures across a 64 KiB boundary, malformed/high-entropy PE fixtures, chunked AES-256-GCM quarantine, multi-chunk restore, collision refusal, ciphertext tampering and restore-path tampering. The ContextClassifier tests cover the packaged taxonomy and boundary cases. The POSIX permission probe in the advanced security self-test runs on Linux; Windows CI skips only that POSIX-specific probe and still compiles the full source tree and runs the cross-platform scanner/quarantine/CLI tests.

The CI workflow separately runs Java 21 integrated application/source-bundle tests, Go bridge tests and strict C11 authorization tests. The firewall policy and headless UI tests validate input handling and generated nftables rules, not live packet enforcement; that requires a controlled Linux target test. A CI pass proves only the exercised tests; it does not prove complete host protection.

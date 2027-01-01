# Beelzebub AV — Folder Command Deck

**Purpose:** user-space, on-demand file inspection with local SHA-256 indicators, EICAR test detection, conservative script heuristics, optional selected-folder monitoring and explicitly confirmed quarantine/restore.

**Maturity:** functional Java 17+ user-space scanner with Swing UI. This deck describes its operator surface and must not imply kernel-level protection or malware-prevention guarantees.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Select a scanner operation and inspect its limits | Scan, signatures, findings, watch folders, quarantine, restore, local settings |
| **Center — Context Workbench** | Configure and preview one bounded operation | Selected root, scan scope, file/depth limits, progress, selected finding, confirmation summary |
| **Right — Live State, Schema & Execution Log** | Display evidence from the scanner actually run | Scan status, counts, skipped/failure counts, SHA-256, finding severity, signature provenance, event log and restore verification |

## Capability Index

- **On-demand scan:** recursively inspect a user-selected directory; walk depth is bounded to 64 and file count to 100,000.
- **Streaming SHA-256:** hash regular files up to the current 1 GiB per-file ceiling.
- **EICAR detection:** detect the standard test string, including across input-buffer boundaries.
- **Local indicators:** import a local `SHA256|HIGH|label` or `SHA256|CRITICAL|label` feed. The bundled indicator list is intentionally empty; local imports are not signed/authenticated by the app.
- **Script heuristics:** report multi-token patterns as `SUSPICIOUS`, not confirmed malware.
- **Selected-folder watch:** optional Java WatchService monitoring; it can miss transient events and does not cover unselected paths.
- **Quarantine and restore:** explicit user-approved reversible move, SHA-256 verification on restore, collision-safe destination handling; no automatic deletion.

## Context Workbench

The workbench should expose the selected directory, scan-start action, cancellation, progress and selected finding. Before quarantine or restore it must show the exact source/destination, observed digest and approval requirement. Import should show feed size/count and the absence of trusted signature verification.

## Live State, Schema & Execution Log

- **Observed:** selected root, file count, bytes, skipped items, scan failures, SHA-256 and concrete match result from the completed scanner run.
- **Derived:** heuristic severity and the distinction between confirmed test-string/hash match and suspicious script pattern.
- **Pending:** trusted/signed indicator feed, automatic signature updates, publisher trust verdicts, kernel minifilter, process execution blocking, memory/network/boot scanning and durable central event service.
- **Unknown:** files outside selected roots, transient changes missed by WatchService, unscanned files due limits or access failures.

Every finding must preserve its evidence class. A heuristic is not a confirmed malware verdict. A quarantine move is not disinfection.

## Safety and host boundary

The application remains user-space. It must not silently scan the whole system, install drivers, block processes, disable security controls, execute a quarantined payload, or delete evidence. Quarantine and restore require explicit user action and must preserve recoverability.

## Verification status

Use the app's JDK 17+ `./test.sh` suite for EICAR boundary, signature parsing, script heuristic, symlink, quarantine and restore cases. The command deck must show test status from a real run; it must not infer a passing test from the existence of the script.

# Unified AV integration v1

**Status:** partial integration contract. This document describes present runtime truth and the safe cross-repository ownership boundary; it is not a claim that DAK currently has complete endpoint prevention.

## Ownership

- **DAK** owns the OS security event contract, endpoint scanner integration, native security event engine, service lifecycle and the final capability/enforcement boundary.
- **Reaper** owns shared product policy, typed AV report contracts and cross-project orchestration. It must not bypass DAK capabilities.
- **Pytyliki** owns bounded native mechanisms and future host/kernel sensor adapters. Its scanner tooling is not a substitute for a DAK kernel service.
- **OPlague** is a read-only driver/device/package evidence workbench. It must never install, load, remove or mutate drivers or devices.
- **VentuSample** keeps its offline audio/product scope. Its Beelzebul component scans repository/source content only and does not become a host daemon.

The machine-readable ownership and maturity record is 'security/av-integration.v1.json', validated by 'schemas/av-integration.v1.schema.json'.

## Keep the two scanner classes separate

DAK's 'apps/beelzebub-av/' is a local user-space file scanner. It supports on-demand scanning, streaming SHA-256, built-in and manually imported local indicators, conservative script heuristics, user-approved quarantine/restore and a best-effort watcher for explicitly selected directories. It is useful protection, but the watcher is not a blocking filesystem filter and the local indicator import is not a signed update channel.

The 'Beelzebul' engines in 'tools/beelzebul.py' and 'security/beelzebul/' are development-time repository scanners. They review source, configuration, secrets and CI/workflow risks in read-only mode. They do not scan a running host, inspect process memory or prevent execution. The shared scanner core is kept byte-identical across Pytyliki, Reaper, OPlague and VentuSample; each repository may retain its own workflow and documentation adapter. The federation check compares only shared core files, not intentionally repository-specific CI workflows.

## Trusted malware verdict hand-off

The existing normalized event contract remains 'duckos.security-events.v1'. A trusted scanner adapter may submit a 'file.modify' event with a bounded 'indicator' identifier and the new 'DUCKOS_SECURITY_FLAG_MALICIOUS_CONTENT_MATCH' flag after it has independently verified the file content against an active detection source.

The flag has deliberately narrow semantics:

1. The event producer must be authenticated by the OS adapter. A user-supplied 'source_trust' value is not trusted.
2. The flag is accepted only on 'file.modify' events and requires a non-empty 'indicator'.
3. The C11 engine sets 'DUCKOS_SECURITY_IND_KNOWN_MALWARE', raises the risk score to at least 80 and returns 'CRITICAL / BLOCK'.
4. The result remains 'advisory_only = 1'. No file deletion, quarantine, process termination or execution block is performed by this event engine.

This makes the verdict consumable by the common event/policy plane without granting the scanner ambient privilege. A future event adapter may normalize close-write/execute observations to the versioned event contract; an actual kernel file/exec hook is still a separate implementation gate.

## Current capability truth

| Capability | Current state | Boundary |
|---|---|---|
| On-demand file scan | Available in user space | Local scanner; no kernel mediation |
| SHA-256 indicators | Available | Built-in/local list; local imports are unsigned |
| Script heuristics | Available, conservative | Suspicious verdicts require review |
| Quarantine and restore | Available with explicit user approval | User-space service; collision and integrity checks |
| Selected-directory watcher | Best effort | Notifications only; not an execution/file-open block |
| Behavioral event scoring | Available in C11/Python policy foundation | Advisory; no automatic response |
| Signed detection bundle | Specified | Ed25519/RFC 8785 verifier, trusted key store and anti-rollback activation are not delivered here |
| On-access blocking | Not implemented | Requires native filesystem sensor and broker |
| Process execution prevention | Not implemented | Requires a process-exec sensor and OS enforcement |
| Network/memory scanning | Not implemented | No live network or memory sensors |
| Self-protection/watchdog | Not implemented | Requires privileged service lifecycle and protected storage |

A timeout, unsupported format, missing policy, unavailable broker or incomplete scan must be reported as incomplete/degraded, never silently converted to a clean verdict.

## Resource and false-positive policy

Use a staged scan: identity and size checks; fast allow/exclusion gate; exact hash/indicator lookup; bounded static analysis; then event correlation. Expensive parsing belongs behind strict byte, depth, time and concurrency budgets. Cache only results whose content identity and active policy version are still valid; path/mtime alone is not proof of unchanged content. Keep exclusions exact, reasoned, owner-attributed and expiry-bound. Repository build directories may be excluded from deep static analysis, but no broad host-level exclusion should silently suppress a file execution check.

Quarantine is reversible. Preserve original path and metadata, content hash, matching rule, active bundle/policy version and timestamps. Restore must refuse to overwrite an unrelated destination and must verify content integrity before restoring. Automatic destructive deletion is not permitted.

## Production gates still open

1. A locally provisioned trust root and Ed25519 signature verifier with anti-rollback/high-water storage.
2. Atomic signed-bundle activation and rollback after a failed verification or health check.
3. A bounded, isolated scan worker with archive expansion and parser budgets.
4. A safe content-identity cache and deterministic invalidation strategy.
5. A native filesystem sensor for create/close-write/rename/execute, with complete event delivery and backpressure accounting.
6. A process-execution mediation path that can reject a known-malicious image before execution.
7. A privileged DAK decision broker enforcing per-operation capabilities and requiring explicit approval for restore/isolation/termination.
8. Protected quarantine storage, watchdog lifecycle, audit rotation and resource metrics.
9. False-positive, fuzz, load, latency and real-target qualification across supported filesystems and hardware.

Until those gates pass, DAK's AV should be labelled **partial user-space protection with advisory native event analysis**, not full real-time production antivirus.

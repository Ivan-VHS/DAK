# OPlague Driver & Shell Manager v1

**Status: deterministic local policy and planning core implemented; native mutation, cloud transport and OS shell providers are not yet implemented.**

## 1. Scope and trust boundaries

OPlague is extended from a read-only inventory and package inspector into a local-first driver-management workbench. Version 1 adds the decision and orchestration model around the existing inspection adapters. It does not cross the system-mutation boundary.

The architecture has four trust zones:

1. **Read-only host evidence** — existing PCI/USB inventory, bounded INF/ZIP/UDRV parsing, SHA-256 calculation and selected Authenticode inspection.
2. **Local manager policy** — the new oplague-manager Rust crate evaluates candidates, creates preflight plans, models transaction transitions, describes cache retention and decides when shell notices should appear.
3. **Unprivileged desktop** — the Slint client displays the evidence and manager status. It does not receive an elevated token.
4. **Optional catalog provider** — a future metadata-only provider may implement CatalogProvider. It may deliver signed catalog metadata and revocations over authenticated TLS. It has no operation, command or remote-control API.

No untrusted catalog, package manifest, UI request or cloud response is authority to mutate the host. Any future privileged service must independently authenticate the caller, validate the exact device and package again, enforce a local policy, obtain explicit confirmation, create and verify recovery evidence, and serialize the operation.

## 2. Implemented modules

| Module | Implementation | Current boundary |
|---|---|---|
| catalog | Exact normalized hardware-ID matching, OS build and architecture checks, pinning, beta policy, signature/source assessment, deterministic ranking | Candidate triage only; not a compatibility verdict |
| operations | Preflight checks, critical-device network recovery gate, operation plan, finite-state transition graph and monotonic in-memory journal | Never invokes an installer or OS command |
| offline | Revisioned metadata cache, atomic delta validation, revocation handling, LRU eviction proposal and explicit-consent aggregate outbox | No network provider, artifact downloader or file deletion |
| shell | Quiet defaults, notification deferral during fullscreen/presentation/call/recording and hot-plug event grouping | No tray icon, context-menu registration or notification API |
| DashboardStatus | Honest local/offline status supplied to the desktop | Reports missing providers rather than fabricating connectivity |

The workspace continues to forbid unsafe Rust. oplague-manager depends only on oplague-core and the standard library. Reaper adds a second deterministic admission policy in integrations/reaper/driver_operation_preflight.rpr; its only positive result is PLAN_ONLY_READY.

## 3. Candidate assessment

The ranker requires exact equality after safe case normalization. It does not use substring matches, fuzzy matching or a "newest is always best" rule.

Assessment inputs:
- Device hardware IDs from the local inventory.
- Package-declared hardware IDs.
- Current OS build and architecture.
- User/policy beta setting and optional pinned version.
- Package SHA-256 syntax, platform signature result and provenance class.
- Optional stability sample counts.

The result is one of Eligible, ManualReview or Blocked. Unknown signature/source/build evidence moves a candidate to manual review. An invalid signature, an exact-ID mismatch, an architecture/OS mismatch, a malformed digest, a disallowed beta channel or a pin mismatch blocks it. The ordering score is deterministic and explicitly **not a probability, trust certification or safety score**. Stability weighting is withheld until at least ten observations exist.

## 4. Preflight and transaction model

The manager checks:
- Authenticated local service identity and required elevation.
- Explicit confirmation of the exact target/change set.
- Verified recovery snapshot.
- Artifact hash and platform signature evidence.
- Hardware/OS/architecture compatibility evidence.
- Free staging space, unlocked target files and an offline artifact copy.
- Power and maintenance-window conditions.
- For an active network device, an alternate network route.

The modeled state graph is:

~~~text
PLANNED -> PREFLIGHT -> SNAPSHOT_CREATING -> STAGING
       -> APPLYING -> VERIFYING -> COMPLETED
                                -> REBOOT_REQUIRED -> VERIFYING
       -> ROLLING_BACK -> ROLLED_BACK
                       -> FAILED_PARTIAL
Any pre-mutation guard can lead to FAILED.
~~~

TransactionJournal uses host-supplied monotonic elapsed milliseconds and rejects illegal transitions, reason-code injection and time regression. It is currently in-memory. The existing Evidence Case v1 can preserve reviewed inspection evidence locally, but desktop-integrated durable transaction storage is still a separate task.

**Important:** create_operation_plan always returns a plan-only disposition when the guards pass. No code in this crate stages, installs, removes, enables, disables, unloads or rolls back a driver. A passing preflight is not permission to execute.

## 5. Offline catalog and cache

CatalogCache keeps versioned package metadata and applies only deltas whose base revision matches the local revision. Revocations remove package metadata from the active index. The cache is usable without a provider. A provider failure leaves cached information available and reports Offline or Stale.

plan_cache_eviction returns a proposed LRU removal list and byte estimate. Pinned artifacts and artifacts held for rollback are protected. It does not delete files.

CatalogProvider is a narrow metadata-only interface. No production cloud endpoint, CDN downloader, range-resume client, signature-verification keyring or tenant policy server is configured in v1. A future provider must authenticate the server, verify signed catalog manifests and keep artifact distribution separate from control-plane metadata.

## 6. Telemetry and privacy

Telemetry defaults to Disabled. UpdateChecksOnly permits freshness checks but does not enqueue diagnostics. Only AnonymousStability allows aggregate success/failure/rollback counters into the bounded local outbox. The record intentionally has no device ID, serial number, user name, local path or hardware fingerprint.

The outbox has no sender. A future sync adapter must show a preview, obey explicit consent, enforce expiry/quotas and use bounded retry with backoff. No telemetry is transmitted by this crate.

## 7. Shell behavior

ShellPreferences::default() enables policy switches for optional context-menu/tray/quick-panel adapters, permits critical notices and suppresses routine warnings. notification_decision defers eligible notices during fullscreen, presentation, call or recording activity. group_shell_events collapses hot-plug bursts into category summaries with at most three example labels.

These are policy functions, not an installed OS shell extension. No process injection, Explorer patching, global hooks or privileged UI is used. A future host shell adapter must use documented extension points and communicate with the service over an authenticated, ACL-protected local IPC channel.

## 8. Repository capability boundaries

| Existing repository capability | OPlague use | What it does not imply |
|---|---|---|
| Reaper | Existing deterministic UDRV inspection-admission policy in integrations/reaper/udrv_inspection_policy.rpr | Does not inspect files or execute driver operations |
| Pytyliki | Optional future ingestion of bounded read-only processor evidence using pytyliki.report.v1 | No CPU tuning, interrupt control or driver writes |
| MEMENTO | Optional future mapping of reviewed events to local-first RIFT records | No cloud synchronization or live notification service is enabled here |
| Duck host shell | Future unprivileged surface for status and quick actions | Current Duck kernel/shell does not gain driver authority from this desktop client |

Peer repositories are not copied into OPlague or pulled automatically. Integration must preserve their own build contracts, licenses and evidence provenance. VentuSample is unrelated to this system-management scope and is not a dependency.

## 9. Remaining platform work before real driver operations

1. Complete Windows SetupAPI/Configuration Manager inventory and richer Linux/macOS inventory, with explicit provider coverage.
2. Define a separately packaged privileged service, service identity, ACL-protected IPC, request nonce/replay protection and per-command authorization.
3. Implement platform-specific signed package verification and official OS installation APIs; do not use shelling out to arbitrary package payloads.
4. Connect verified restore-point/snapshot and post-boot health-check providers before any write path is enabled.
5. Add durable transaction storage and crash recovery, with an append-only evidence receipt.
6. Add a signed catalog manifest/key-rotation/revocation protocol and a real metadata provider; keep binary delivery separate.
7. Implement documented OS shell extension points and tests for quiet behavior, multi-monitor/fullscreen modes and recording sessions.

Until these gates have independent integration and security tests, all driver-changing controls remain unavailable.

## 10. Verification

Check and run the Reaper policy with the Reaper reference runtime:

~~~sh
python -m reaper --check integrations/reaper/driver_operation_preflight.rpr
python -m reaper integrations/reaper/driver_operation_preflight.rpr
~~~

Run the Rust workspace tests and quality checks:

~~~sh
cargo fmt --all -- --check
cargo test --workspace
cargo clippy --workspace --all-targets -- -D warnings
cargo build -p oplague-desktop
~~~

The manager unit tests cover exact hardware matching, review/block decisions, deterministic ordering, revision validation, protected cache eviction, telemetry consent/capacity, network fallback, non-executable planning, transaction transitions and monotonic journal sequencing.

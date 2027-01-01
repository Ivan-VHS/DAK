# Feature matrix

| Module | Output | Boundary |
|---|---|---|
| Device inventory | PnP identity, IDs, status, parent, class and active driver metadata | Windows inventory |
| Device management | Enable, disable and restart by exact PnP instance ID | Explicit plan, typed confirmation, elevation and post-state check; critical classes blocked |
| Driver Store | Stage and install/update signed INF packages; remove unused OEM packages | Windows PnPUtil; package hash/catalog checks, backup and audit; no force |
| Driver rollback | Restore the exported previous OEM INF after a verified update | Only when the new package is bound to the transaction target alone |
| INF/ZIP | metadata, paths, SHA-256 and archive-risk triage | no payload execution; risk indicators are not malware verdicts |
| Authenticode | Windows signature status, signer and timestamp metadata | selected files only; no safety verdict |
| Architecture | x86/amd64/arm/arm64/ia64 mapping | target evidence |
| Compatibility | exact normalized hardware-ID edges | candidate only; not Windows driver ranking |
| UDRV v1 | manifest, file sizes, SHA-256 | bounded inspection |
| OPL v1 | typed inspection programs for INF/UDRV/PE/SYS/DLL and JSON/INI; static PE imports/exports | workspace-confined inspection language; no arbitrary host code |
| Batch reports | ordered summaries and fingerprint | local only |
| Evidence Case v1 | bounded local JSON case file, per-entry SHA-256 and append-only hash chain | hash chain is not a signature |
| DRIVE-LENS | HMAC pseudonyms and provenance | no compatibility verdict |
| Snapshots | versioned device JSON | offline comparison and change evidence |
| Metrics | weighted distance, cosine, variance | supplied values |
| Driver candidate policy | exact Hardware ID, OS build, architecture, signature/provenance, pin and beta checks | ranked review aid; not compatibility certification |
| Driver operation plans | preflight guards, network fallback requirement and transaction state graph | plan-only; no service or system mutation |
| Offline catalog | monotonic metadata deltas and revocation handling | local cache contract; no production cloud provider |
| Artifact cache | LRU eviction proposal with pinned and rollback protection | plan only; no files deleted |
| Telemetry outbox | explicit-consent aggregate stability counters | local bounded queue; no sender |
| Shell policy | quiet defaults, activity-aware deferral and hot-plug grouping | no installed tray/context-menu/notification provider |
| Reaper | bounded UDRV admission policy | deterministic budget check only |
| Pytyliki | native metric cross-check | explicit trusted library; read-only |
| MEMENTO | local-first record model | optional future adapter; not wired into runtime |

OPlague can change selected Windows device and Driver Store state through its guarded transaction service. It does not certify every package, perform firmware changes or guarantee rollback on every device.

# BAV / Beelzebub AntiVirus — unified security architecture v1

**Product identity:** BAV (Beelzebub AntiVirus)  
**Integration owner:** DAK user space and DAK native security boundary  
**Status:** integrated foundation / partial endpoint-protection product  
**Canonical scanner:** `apps/beelzebub-av` (unified Java 21 application + checksum-pinned advanced core)  
**Native policy anchor:** `foundation/security.c` + `foundation/security.h` (C11)

## 1. Product boundary

BAV is the single user-facing security product that coordinates specialised defensive components. It does not collapse their results into one undifferentiated “malware” score. Every signal retains its source, schema, coverage and trust level.

The product MUST remain local-first, offline-first for file scanning, privacy-preserving and explicit about uncertainty. It MUST NOT execute inspected content, silently delete files, upload samples, install or modify drivers, alter firmware, or claim enforcement that the current host does not provide.

## 2. Unified component map

| Component | Canonical source | Responsibility | Result channel | Current maturity |
|---|---|---|---|---|
| Quick File Scanner | `apps/beelzebub-av/src/main/java/ai/duckos/beelzebub/ScannerEngine.java` | Recursive selected-path scanning, local SHA-256, EICAR, bounded script heuristics, one-level ZIP member inspection | Limited local findings + coverage state | Implemented foundation; not a vendor-grade clean verdict |
| Advanced Multi-Engine | `security/beelzebub-av/src/main/java/dev/ivanvhs/beelzebub/engine/AntivirusScanner.java` | Same immutable snapshot scanned by Ed25519-verified SHA-256 intelligence, ClamAV INSTREAM and optional YARA-X | CLEAN / MALICIOUS / INDETERMINATE | Implemented core, consolidated at build time; ClamAV and trusted local feed required for CLEAN |
| Signed Intelligence / Rollback | `security/beelzebub-av/src/main/java/dev/ivanvhs/beelzebub/hash/` | Detached Ed25519 verification, expiry/minimum-version validation and local monotonic version ledger | Authenticated hash evidence | Implemented; publisher key/feed provisioning remains operator-managed |
| Secure Snapshot / Process Isolation | `security/beelzebub-av/src/main/java/dev/ivanvhs/beelzebub/fs/`, `engine/BoundedProcessRunner.java` | No-follow file capture, stable identity checks, bounded work directory, fixed argv and subprocess time/output limits | Snapshot provenance + bounded engine process | Implemented user-space controls; not a kernel sandbox |
| Signature Catalogue | `Support.java`, `src/main/resources/signatures.sha256` | Built-in and manually imported SHA-256 indicators | Exact-hash evidence | Implemented; bundled catalogue is intentionally empty and local imports are unsigned |
| Quick Quarantine & Recovery | `Support.java` / `QuarantineService` | Explicit reversible local move, metadata, hash checks, restore without overwrite | Quarantine transaction record | Implemented user-space workflow; native broker not wired |
| Encrypted Quarantine | `security/beelzebub-av/src/main/java/dev/ivanvhs/beelzebub/quarantine/` | AES-256-GCM authenticated encrypted copy, user-owned key and integrity-checked restore | Encrypted quarantine object | Implemented; does not delete original file and key custody remains operator responsibility |
| Audit Chain | `security/beelzebub-av/src/main/java/dev/ivanvhs/beelzebub/audit/` | Append-only local hash-chain records and strict audit verification | Integrity verification result | Implemented local tamper-evidence; no remote anchor or privilege-resistant storage |
| Live Guard | `Support.java` / `ScanWatcher` | WatchService on explicitly selected directories | Asynchronous file finding | Partial observation; not an OS-wide filter |
| Linux nftables Host Firewall | `FirewallService.java` / `FirewallPage.java` | Explicit IP-address and TCP/UDP destination-port blocking in one BAV-owned Linux table | Host firewall status + local rule policy | Optional Linux host adapter; not native DAK kernel enforcement |
| Native DAK Firewall | `kernel/net/netstack.c`, `netstack_ipv6.c`, `firewall.c`, `firewall_control.c`, `firewall_system.c`, `udp_sockets.c`, `native/kernel/src/e1000.c` | Bounded IPv4/IPv6 parser, stateless TCP/UDP/ICMPv6 filters, E1000 RX/TX admission gates, UDP ingress/egress hooks | Allow / deny / invalid decision and counters | RX/TX gates linked and attached; physical bind pending safe DMA/IOMMU and poll worker; full TCP stack not implemented |
| Honeypot Event Bridge | `apps/beelzebub-av/bridge` | Local authenticated event ingestion, normalisation and redacted persistence | Honeypot telemetry | Optional bridge; decoy events are not confirmed host infection |
| Beelzebul Repository Audit | `tools/beelzebul.py`, `security/beelzebul.v1.json` | Read-only 66-rule repository/source/CI assurance | Repository audit report | Separate implemented specialist; not endpoint file scanning |
| Red Sparrow Context Review | `security/bav/defender-doctrine.v1.json`, `security/defense-context.v1.tsv`, `apps/beelzebub-av/src/main/java/ai/duckos/beelzebub/context/ContextClassifier.java` | Bounded Unicode-normalized whole-phrase context tagging for explicitly selected text | Context-only review tags | Java 21 runtime and bundled taxonomy implemented; semantic intent assessment remains human-led |
| Native Event Correlator | `foundation/security.c`, `foundation/security.h`, `native/kernel/src/security.c` | Bounded 128-event ring, file-change/entropy, LOLBin and credential signals, causal ancestry and risk recommendations | Advisory event evaluation | Engine and broker initialize during kernel boot; live timestamped VFS/process/network sensor producers remain gated |
| Native Capability Gate | `duckos_security_authorize` | Default-deny capability/approval predicate; includes dedicated file-quarantine action | Authorization decision | Implemented decision contract; it is not a kernel enforcement broker |
| DAK AppGuard / Sandbox Policies | `policy/specs/security/*.rpr`, `dak/security/predictive_guard.rpr`, `kernel/security.rpr` | Capability subsets, trust transitions, MAC, desktop/plugin admission and conservative predictive preflight | Policy decisions | Reaper contracts specified; privileged app broker and OS sandbox enforcement are not wired to BAV |
| Signed BAV Bundles | `schemas/bav-security-bundle.v1.schema.json` | Declarative detection-rule distribution contract | Versioned signed bundle | Schema specified; separate from the advanced engine's signed hash-feed verifier |

## 3. Result separation and promotion rules

A BAV screen may show the following channels together, but it MUST preserve their semantic separation:

1. **Malware evidence** — file hash matches, EICAR test detection, validated static rules or explainable heuristics. A heuristic is labelled `SUSPICIOUS`, not confirmed malware.
2. **Coverage state** — complete, incomplete, cancelled, timed out, budget exhausted, skipped or read failure. Incomplete coverage is never a clean verdict.
3. **Host behaviour** — trusted native event-source observations and bounded correlations. Honeypot telemetry remains tagged as decoy-originated evidence.
4. **Repository assurance** — Beelzebul's 66 rules report source-tree quality/security findings. It does not establish whether a host file is malware.
5. **Context review** — Red Sparrow's Java 21 whole-phrase classifier adds descriptive tags to explicitly selected text. A topic match, country, nationality, quote or benign contextual discussion cannot create a malware verdict, block an execution request or trigger quarantine.
6. **AppGuard state** — manifest admission, requested capability subset and sandbox readiness are policy checks. A result such as `sandbox-eligible` or `admit-policy-only` is not proof that a process is actually sandboxed.
7. **Action state** — recommendation, authorised request, broker acceptance and actual enforcement are distinct states. A recommendation must never be displayed as “blocked” or “isolated”.

No automatic cross-promotion is permitted between these channels. In particular, a honeypot event, repository audit warning or Red Sparrow context tag cannot independently create a malicious file verdict.

## 4. File scanning and resource budgets

The Quick Scanner performs bounded streaming inspection and does not execute scanned files. Its empty/unsigned local list and heuristics cannot establish a vendor-grade clean result. The Advanced Multi-Engine profile snapshots the input once and asks each configured detector to inspect the same captured bytes. The scanner includes SHA-256 matching, EICAR recognition across read-buffer boundaries, conservative multi-token script heuristics and one-level ZIP member streaming without extraction to disk.

The current profile imposes explicit limits on per-file bytes, total bytes, elapsed time, directory depth, file count, archive count, ZIP entry count, per-entry expansion, total expanded bytes and expansion ratio. Nested archives and unsupported compressed/container formats are reported as incomplete. ZIP extraction is not performed.

Before and after inspection, the scanner checks file identity, size and modification time. It opens files without following symbolic links where the host provider supports `NOFOLLOW_LINKS`. An unsupported provider or a file mutation must fail visibly rather than be reported clean.

Quick CLI contract: `0` means complete traversal with no matches in its limited local ruleset, not a malware-free verdict; `1` means local findings; `2` means incomplete coverage. The Advanced CLI uses `0` for CLEAN only when signed hash intelligence and required ClamAV both complete without a match, `2` for MALICIOUS, `3` for INDETERMINATE, and `64` for invalid usage/configuration. A consumer must inspect the report's coverage and engine statuses.

## 5. Quarantine and restoration

Quarantine remains an explicit user-approved operation. It is not automatic deletion or disinfection. Storage is separated from ordinary application data and is private on POSIX systems where supported. Metadata is bounded and versioned. File hashes are verified before restoration. Symlink paths and existing destinations are rejected. A failed quarantine transaction attempts to restore the source object.

The C11 gate now defines `DUCKOS_SECURITY_OP_FILE_QUARANTINE` and `DUCKOS_SECURITY_CAP_FILE_QUARANTINE`. The gate requires fresh evidence, valid policy, explicit human approval, verified content, an authorised target and a malicious verdict. This is an authorisation decision only. Java's local quarantine workflow is not yet wired to a privileged DAK broker, and no kernel file interception or process blocking is implied.

## 6. Threat-intelligence trust

The Quick Scanner's checked-in SHA-256 list is empty by design; its manual imports are unsigned and not authenticated publisher intelligence. The Advanced Multi-Engine core verifies a detached Ed25519-signed SHA-256 feed, enforces expiry and minimum version, and tracks a local high-water mark to reject rollback. The operator must provision a trusted public key and signed feed; no vendor corpus/key is bundled.

The `.bav` v1 schema remains a separate declarative rule-bundle contract; schema validation is not signature verification. The advanced SHA-256 feed verifier does not automatically implement `.bav` bundle activation or revocation.

## 7. Explicitly not implemented

The current branch does not establish:
- a kernel minifilter or complete file open/write interception;
- process execution blocking, process termination or memory scanning;
- deep-packet/payload scanning, per-process network attribution or system-wide DAK network isolation; the current native core contains an IPv4 policy evaluator, capability-gated kernel rule mutation API and UDP socket hooks only, without an operational NIC driver, full TCP/IPv6 path or BAV-to-kernel IPC broker;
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
- Java 21 unified JAR compilation, the core 32-assertion security regression harness, file-scanner/quarantine tests and the packaged ContextClassifier self-test;
- C11 native security-gate tests (including negative authorization cases);
- Go bridge unit tests;
- schema validation and the existing Beelzebul/Red Sparrow suites where applicable;
- CI execution on the PR branch.

The exact command results and supported runtime profile must be recorded. A build or test pass proves only the exercised code and fixtures, not whole-host antivirus effectiveness.


## 9. Kernel integration boundary

The Stage 1 freestanding kernel now links and initializes the BAV IPv4 firewall policy core, while the native event/risk engine is initialized as an advisory kernel component. The NIC, live TCP/IPv6, file-open/execute hooks, authenticated BAV IPC broker and signed `.bav` activation remain distinct release gates. See [BAV Kernel Integration v1](BAV_KERNEL_INTEGRATION_V1.md) for the exact build, evidence and remaining qualification matrix.


## BAV file guard and live observations

The boot VFS is attached to BAV's native file guard before normal task startup. The open path evaluates stored bytes before returning a descriptor; writes are checked before mutation and the full resulting file is re-observed. The DABI64 loader source also performs a full-image execute admission check before ELF parsing. In the current Stage 1 image, the DABI64 loader remains a separate compiled object and is not yet the scheduler's active process-entry path. Successful and denied VFS decisions are kept in a fixed 64-record kernel file event journal with sequence/PID/path/SHA-256/verdict, but no monotonic timestamp is fabricated and the records are not yet forwarded into the general security risk correlator.

## BAV process broker and packet enforcement

BAV's kernel broker is a separate kernel-only C11 module. It issues an opaque handle bound to an authenticated `(pid, generation)` principal and retains the underlying Capability Ledger handle in kernel memory. Firewall mutation validates that exact owner pair and process revocation invalidates the broker handle and revokes the ledger capability. IPv4/IPv6 frame parsing and stateless TCP/UDP/ICMPv6 firewall rules are linked into the Stage 1 image; the E1000 driver calls the firewall on RX and TX before passing a frame upward or submitting a descriptor. The DMA manager still fails closed until an IOMMU/DMA provider is qualified, and user IPC, live network poll worker, file/execute hooks and trusted timestamped sensors remain separate integration gates. See [BAV Kernel Integration v1](BAV_KERNEL_INTEGRATION_V1.md).

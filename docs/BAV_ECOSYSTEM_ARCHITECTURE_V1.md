# BAV Ecosystem Architecture v1

**Status:** approved architecture baseline; implementation remains component-specific  
**Product owner:** Ivan-VHS/DAK  
**Contract and repository-scanning owner:** Ivan-VHS/Reaper  
**Consumer set:** DAK, Reaper, Pytyliki, OPlague, VentuSample, Kaskad, Ynifed, MEMENTO, SAM, Kungen

## 1. Goal

Bring the existing antivirus, repository-security, runtime-guard, privacy and supply-chain work under one BAV product architecture without duplicating engines or conflating unlike evidence. DAK is the endpoint-protection authority. Reaper owns the cross-project integration contracts and the Beelzebul repository-security implementation. Each other repository owns only its domain-native adapter and local controls.

This document is an architecture contract. A consumer manifest or this document is not proof that a scanner, kernel hook, sandbox, signature feed, quarantine broker or enforcement mechanism is implemented.

## 2. Approaches

1. **Federated BAV with DAK authority (selected).** DAK owns endpoint protection and signed .bav bundles; Reaper owns versioned ecosystem contracts and source/repository scanning; projects consume those contracts through narrow adapters. It preserves mature components and makes ownership auditable.
2. **A new standalone BAV repository.** This adds a second product repository and requires moving or maintaining the DAK endpoint engine. It adds migration cost without solving a present ownership gap.
3. **Copy every engine into every repository.** Rejected because signatures, policy, detection behavior and fixes would drift, while large applications would gain unnecessary dependencies.

## 3. Ownership

| Area | Owner | Contract / boundary |
|---|---|---|
| Endpoint file inspection, malware rules, signed detection bundles, user-space quarantine and restore | DAK | DAK.bav.security-bundle.v1; DAK endpoint service |
| Privileged endpoint response, kernel hooks and system-wide enforcement | DAK | Separate native capability and explicit maturity gate; not inferred from user-space code |
| Ecosystem consumer contract, adapter registry and report compatibility | Reaper | bav.ecosystem.consumer.v1; versioned compatibility tests |
| Repository/source scanning and 66-rule Beelzebul policy | Reaper | beelzebul.security.v1; beelzebul.report.v1 and Reaper's bav.security.report.v1 remain distinct documented report contracts |
| Java AST security scan | Reaper | Java Guard is repository/SAST evidence, not a host malware verdict |
| AppGuard 666 | Reaper catalog; enforcement owned by the relevant host/runtime | Catalog-only unless a control has implementation and test evidence |
| Sensitive-topic/context review taxonomy | DAK policy; Reaper adapter | bav.red-sparrow-defender.v1; informational/review-only, never malware evidence |
| Domain adapters | Each consumer repository | No ownership of DAK endpoint signatures or Reaper canonical repository policy |

The current 66-rule copies in consumer repositories are mirrors, not independent policy authorities. They must be checked against the Reaper canonical source and must not drift.

## 4. Contracts already present

- DAK's endpoint bundle schema is DAK.bav.security-bundle.v1, defined by schemas/bav-security-bundle.v1.schema.json. The .bav file type is reserved for declarative signed BAV detection-policy bundles.
- DAK's Red Sparrow context doctrine is bav.red-sparrow-defender.v1. It is a context-review vocabulary, not a malware signature list.
- Reaper has bav.security.report.v1 for its combined Beelzebul + Java Guard repository/source scan.
- Beelzebul has its own beelzebul.security.v1 policy and beelzebul.report.v1 repository scan contract.
- Existing endpoint and repository reports remain separate until a separately versioned federation envelope, with tests for evidence provenance and verdict isolation, is implemented.

## 5. Verdict domains

Do not collapse these signals:

- **Endpoint malware:** DAK scanner evidence from content hashes, bounded byte-pattern analysis and independently verified detection sources.
- **Repository/source security:** Reaper/Beelzebul findings about secrets, source patterns, dependencies, workflows and repository integrity.
- **Java SAST:** syntax-aware source findings from Java Guard.
- **Context review:** Red Sparrow tags and review evidence only.
- **Privacy and host integrity:** owner-visible, locally collected metadata and platform evidence.
- **Supply-chain provenance:** hashes, signatures, signer identity, version, source and release metadata.

clear from one component means only that component's declared scan completed without its own blocking findings. It is never a global malware-free or security certification. Missing, timed-out, unsupported or malformed evidence is unknown/error/review, never silently clear. A context match alone must never raise malware confidence, block execution, quarantine a file, delete data or revoke a capability.

## 6. Ecosystem adapter contract

Every repository adds security/bav-ecosystem-consumer.v1.json and declares its exact repository identity and adapter role, component ownership and maturity, DAK endpoint-bundle and Reaper repository-policy authorities, consumed/provided contracts, allowed local evidence surfaces, non-goals and forbidden side effects.

The canonical JSON Schema is DAK/schemas/bav-ecosystem-consumer.v1.schema.json. Consumer manifests are declarative inventory, not executable security policy. They do not grant capabilities.

An adapter may call a scanner only through a documented, bounded interface. It must pass explicit inputs, preserve source component and policy identifiers, return structured errors, and avoid implicit FFI, remote uploads or execution of inspected content. Each adapter must have native tests before its state can advance from specified to implemented or verified.

## 7. Required global safety properties

1. Local-first and offline-first scanning; no remote sample or report upload by default.
2. Read-only inspection by default; scanned files, archives, plugins, scripts and project code are never executed as a scan side effect.
3. Bounded file counts, sizes, archive depth, expansion ratio, recursion, memory, CPU, queues and time.
4. Strict path and symlink handling; no path traversal or time-of-check/time-of-use trust shortcuts.
5. Verify bundle schema, signature, publisher trust, expiry, sequence/anti-rollback and target compatibility before activation. Schema validation alone does not verify a signature.
6. Redact secrets and minimize personal/device data in findings and audit records.
7. Quarantine only after a separate malware verdict and response authorization; preserve integrity-checked restore and an append-only local audit trail.
8. No silent deletion, covert monitoring, keylogging, message interception, credential harvesting or remote exfiltration.
9. No broad privilege. Any privileged response is a separate DAK native broker with scoped, short-lived authority, human approval where required, audit and recovery.
10. Do not change existing project functions, language runtimes, product ownership or unrelated audio/GUI subsystems as part of this integration.

## 8. Repository responsibility map

| Repository | Adapter responsibility | Explicit exclusions |
|---|---|---|
| DAK | Endpoint BAV authority, signed bundle format, scanner, quarantine/recovery and local audit | No claim of kernel enforcement until native hooks and tests exist |
| Reaper | Ecosystem contract authority, Beelzebul repository scan, Java Guard and policy/report compatibility | No claim that repository scans are endpoint AV |
| Pytyliki | Windows-native source/tooling and security diagnostics | No new surveillance runtime or unverified privileged driver |
| OPlague | Read-only driver, device, package and artifact evidence | No driver installation, device mutation or payload execution by scanning |
| VentuSample | Offline project, preset, sample and plugin-metadata integrity | No microphone surveillance, background recording or endpoint agent |
| Kaskad | Integrity and provenance of research code, fixtures and generated artifacts | No always-on host agent |
| Ynifed | Data-contract, policy-metadata and decision-snapshot integrity | No hardware access or unimplemented DB authorization |
| MEMENTO | Local workspace, attachment and snapshot integrity | No hidden observation, location tracking or network sync |
| SAM | CI/CD policy gate and merge eligibility based on required security checks | No auto-merge when BAV is missing, stale, failed or ambiguous |
| Kungen | Integrity of educational content, lesson packages and release artifacts | No device telemetry or unrelated runtime security agent |

## 9. Maturity and rollout

- **Phase 1 — contract:** publish this architecture, consumer schema and per-repository manifests. This phase records ownership and does not add new detection/enforcement code.
- **Phase 2 — validation:** add offline schema validation, byte-identical policy-mirror checks and a compatibility matrix to CI in each relevant repository.
- **Phase 3 — adapters:** implement and test native adapters on existing project APIs, beginning with DAK endpoint service and Reaper repository scanner; add each consumer's narrow adapter afterward.
- **Phase 4 — evidence federation:** define and test a versioned outer report only after endpoint and repository contracts can be referenced without losing their separate verdict domains.
- **Phase 5 — response:** implement privileged DAK response broker, quarantine authorization and recovery verification separately. Do not enable destructive or automatic response as part of the contract rollout.

No phase is complete merely because a manifest or document is present. Promotion requires source, tests, supported target, CI evidence and a clear ownership record.

## 10. Acceptance criteria

- Every named repository has exactly one consumer manifest validating against the canonical schema.
- DAK remains the only endpoint bundle authority; Reaper remains the only canonical Beelzebul repository-policy owner.
- Mirrors are identical to their canonical sources or fail validation.
- Endpoint, repository, SAST, context, privacy and provenance evidence remain distinguishable.
- Unknown/invalid evidence never becomes clear.
- No consumer gains new privileges, network collection or destructive actions from manifest presence.
- CI validates contracts without executing inspected project content.
- All maturity claims are backed by target-specific tests and build evidence.

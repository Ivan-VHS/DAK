# BAV — unified protection architecture for Ivan-VHS repositories

**Canonical suite:** BAV (Beelzebub AntiVirus / Duck security workbench)  
**Component registry:** security/bav/components.v1.json  
**Registry schema:** schemas/bav-components.v1.schema.json  
**Endpoint engine:** apps/beelzebub-av (Java 21)  
**Repository report:** bav.security.report.v1 in Reaper

BAV is the single product and policy umbrella for protection-related work across the Ivan-VHS repositories. This does not claim that every component already runs inside one process or that every registered control is enforced. The registry records each component's true scope, owner, evidence and maturity so components can be brought together without changing the meaning of their verdicts.

## Component map

| BAV component | Repository | Responsibility | Result type |
|---|---|---|---|
| Endpoint File Engine | DAK / apps/beelzebub-av | Local file scanning, SHA-256 indicators, EICAR, script heuristics, bounded PE inspection, selected-directory monitoring and encrypted quarantine | File findings / incomplete coverage |
| Repository Guard | Reaper / reaper/bav.py | Beelzebul 66-rule repository inspection plus 8 Java Guard checks | bav.security.report.v1 |
| AppGuard | Pytyliki, Reaper, VentuSample, OPlague | Application-boundary checks, policy validation and portable C11 runtime primitives | allow / quarantine / deny / degrade at wired call sites |
| Red Sparrow | OPlague | Read-only content/context triage that requires human review | bav.red-sparrow-report.v1 |
| CareGuard | Application repositories | Application fault containment and controlled degradation | Application/runtime evidence, not malware verdicts |
| Honeypot event bridge | DAK / apps/beelzebub-av/bridge | Local, loopback-only Beelzebub event intake | Telemetry observations |
| Defense-context classifier | Reaper | Descriptive topic tags | Metadata only |

The exact paths, rule counts, maturity markers and constraints live in the machine-readable component registry.

## Verdict isolation

The unified product deliberately keeps several decision domains separate:

1. **Malware verdicts** can only come from the endpoint file engine and verified malware-detection rules. A repository policy match, an AppGuard registry entry or a context tag is not a malware signature.
2. **Repository verdicts** describe source, configuration, workflow and supply-chain evidence. A clean repository scan does not certify the host as malware-free.
3. **AppGuard decisions** apply only where the application actually invokes the policy/runtime check and records evidence. The number 666 is a registry size, not proof that 666 call sites are active.
4. **Red Sparrow findings** are read-only manual-review signals. Its policy disables automatic blocking and quarantine.
5. **CareGuard** handles application faults and safe degradation; it is not an antivirus engine.
6. **Honeypot events** are observations from the event bridge. They do not prove that a local file is malicious.
7. **Defense-context tags** are descriptive metadata and must never increase malware confidence or trigger a block, quarantine or capability revocation.

BAV must never flatten these domains into one numeric security score or turn a review-only signal into an automatic file action.

## Java endpoint engine

The DAK Java 21 application is the single endpoint file-scanning implementation. The current implementation includes:

- bounded recursive scanning without following symbolic links;
- streaming SHA-256 and local indicator matching;
- EICAR test-pattern detection across read-buffer boundaries;
- conservative script-pattern heuristics;
- bounded PE/COFF header and section-table validation;
- executable-section entropy inspection and packer-section indicators;
- best-effort Java WatchService monitoring for explicitly selected directories;
- chunked AES-256-GCM quarantine (64 KiB independently authenticated records with a bounded record count), a random local key in the private BAV data directory, restore-path binding, digest checks, tamper rejection and collision-safe restoration.

PE packing and high entropy are heuristic signals only. They are reported for review, not as proof of malware. Quarantine is user-approved and reversible; BAV does not silently delete files.

The endpoint workbench exposes Brutalist Core, Neon Glass and Nature Tech as shared-shell themes. The current local SHA-256 and exact byte-pattern text feeds remain unsigned. The signed .bav bundle verifier, pinned publisher trust store, anti-rollback activation, update transport, separate policy broker and process-isolated scan worker are not yet implemented. The JSON bundle schema is a data contract, not a signature verifier or enforcement mechanism.

## Repository integrations

Reaper already has a read-only Java/Python BAV repository pipeline. Its Beelzebul policy remains the 66-rule repository policy in that repository; its Java Guard contributes eight supplementary source checks. This is a repository scanner, not a host antivirus.

Veelsevul AppGuard remains the application-policy layer. Its policy registries and C11 runtime stay in the repositories that own the application call sites. No policy copy is proof of enforcement; every claimed active level needs a wired call site and test.

OPlague's Red Sparrow stays separate as manual-review content triage. Its topic/context detections are never imported into the endpoint malware-signature catalogue.

The Beelzebub Go bridge remains a loopback-only telemetry adapter. It is not the Java file scanner and must not store raw request credentials or payloads.

## Integration contract and migration rules

- Keep component IDs and report schemas stable; add a new report version before a breaking change.
- Preserve origin component, rule ID, path, line or file identity, evidence and actual action state in every normalized finding.
- Missing engines, malformed policies, unreadable files, budget exhaustion, watcher overflow and unsupported formats must be reported as incomplete/degraded, never silently as clear.
- No detector may execute inspected input, load untrusted code, follow untrusted symlinks or fetch remote content by default.
- No detection rule may silently delete user files, upload samples or install a driver.
- Only the local policy broker may authorize state-changing operations. The UI is not an enforcement boundary.
- Endpoint scanning and repository scanning retain separate scopes and result semantics. A future cross-repository aggregator must accept only versioned component reports and preserve these boundaries.

## Verification

Run the endpoint Java suite with JDK 21 or newer:

    sh apps/beelzebub-av/test.sh

The suite builds the application, runs the existing EICAR/hash/script/quarantine tests, tests malformed and high-entropy PE fixtures, and verifies AES-GCM quarantine restore, collision refusal and tamper rejection.

Repository and AppGuard checks remain in their owning repositories and workflows. This registry records their integration point; it does not claim that this DAK branch has executed every external repository's CI.

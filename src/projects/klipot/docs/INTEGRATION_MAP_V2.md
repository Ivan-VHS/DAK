# Klipot integration map v2

## Canonical ownership

| Component | Owner / language | Klipot role | Boundary |
|---|---|---|---|
| Klipot control plane | Duck / Python | Local status, scan orchestration, policy, report import, evidence and dashboard | Host-side orchestrator; does not create kernel authority. |
| Portable network / host evaluator | Klipot native / C11 | Bounded IPv4 flow policy, connection state, IOC matching, masked byte signatures and starter behavior indicators | Evaluates supplied records. No packet capture or inline enforcement. |
| Policy contract | Reaper | Deterministic score, severity and response recommendation | Reference policy only; does not execute host actions. |
| Beelzebub AV | Duck / Java 17 | Optional user-space file scanner with explicit quarantine and restore | No kernel minifilter, memory scan or automatic quarantine. |
| Beelzebub event bridge | Duck / Go | Loopback-only, sanitized honeypot event intake | Telemetry adapter; not endpoint antivirus or a network-facing collector. |
| Beelzebul | Reaper repository assurance | Source, repository and supply-chain findings | Not a host-file antivirus. |
| OPlague | OPlague-owned tooling | Device, driver and package evidence | Evidence is not permission to load or install a driver. |
| Duck security foundation | Duck / C11 | Existing event/risk/capability contracts | Klipot does not bypass or replace the native authority broker. |
| Duck agent sandbox | Duck / Python + Bubblewrap | Development-time isolation reference | Not a malicious-file sandbox or Klipot worker. |

## Data path

1. A provider creates a versioned event or report with explicit source identity.
2. An adapter checks size, shape, supported schema and the provenance it can actually prove.
3. Python normalizes accepted data and keeps producer identity and source digest.
4. Local correlation emits a reviewable alert; it does not terminate a process or change a firewall.
5. The local audit journal records the evidence with a tamper-evident hash chain.
6. Reaper classifies risk and returns a response recommendation.
7. Any state-changing host operation is performed only by its specific provider and explicit operator command.

## Non-negotiable integration rules

- Unknown schema, unsupported provider, timeout, skipped file or incomplete scan must never be represented as a clean result.
- A report's self-asserted `trusted` field is not cryptographic provenance.
- Imported bundles, rules, scripts, samples and attachments are data; never execute them as part of ingestion.
- Do not infer process, kernel, firewall or network enforcement from a status panel or policy result.
- Remote/fleet intake remains disabled until authenticated transport, key provisioning, authorization, retention and revocation are designed and tested.

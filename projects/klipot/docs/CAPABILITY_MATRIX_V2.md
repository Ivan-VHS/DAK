# Klipot capability and maturity matrix v2

**Release track:** 0.2 integration proposal  
**Default posture:** monitor / review; no implicit remediation  
**Evidence rule:** a capability is called implemented only when its source, tests and execution boundary exist. A named product category or specification is not proof of a delivered control.

## Network protection

| Capability | Status | Current boundary |
|---|---|---|
| Host firewall inventory | Existing implementation | Reads supported host profile/provider state. |
| Klipot-owned outbound IP block | Narrow host adapter | Single literal IP; requires elevation and exact confirmation. Does not flush other rules. |
| Stateful IPv4 policy evaluation | C11 implementation added in the companion source package | Ordered rules, bounded connection state and expiry. Not a packet hook or installed firewall. |
| Domain / IPv4 IOC matching | C11 implementation added in the companion source package | Match against supplied flow metadata; no DNS sensor or packet capture. |
| Port-scan / SYN burst hints | Starter C11 detector | Bounded counters; advisory only. |
| NGFW / DPI / TLS inspection | Not implemented | No application-aware packet pipeline, payload reassembly or TLS decryption. |
| NAT / proxy / VPN / IPsec / DoH / DoT | Not implemented | Requires platform-specific services and qualification. |

## Endpoint and host protection

| Capability | Status | Current boundary |
|---|---|---|
| On-demand file scan | Existing Python / ClamAV / Beelzebub AV providers | Read-only scan; unavailable or incomplete coverage is never clean. |
| SHA-256 indicators and masked byte signatures | Implemented primitives | No maintained malware corpus is bundled. |
| EICAR and script heuristics | Starter detection | EICAR is a harmless test marker; script matches are suspicious evidence, not a confirmed malware verdict. |
| Behavior event correlation | Starter local rules | Works only over events actually supplied by an adapter. No live process sensor is implied. |
| HIPS / kernel process blocking | Not implemented | Requires a trusted kernel callback, caller identity and capability broker. |
| Quarantine / restore | Specialist Beelzebub AV has explicit user-approved flow | Klipot does not automatically quarantine, delete, restore or kill a process. |
| Secure malware sandbox | Not implemented | The Duck Bubblewrap utility is a development-agent sandbox, not a Klipot malware execution sandbox. |

## Detection, response and data governance

| Capability | Status | Current boundary |
|---|---|---|
| Local security event journal | Implemented primitive | Hash-chain tamper evidence; not a digital signature or protection from a privileged attacker. |
| SIEM-style local correlation | Starter | Bounded local correlation and imported evidence; no fleet collector or enterprise SIEM pipeline. |
| SOAR | Not implemented | Reaper policy produces recommendations; no autonomous host remediation. |
| DLP / WAF markers | Starter C11 primitives | Pattern indicators only; not a production DLP or application firewall. |
| EDR / XDR / MDR | Not implemented as products | No managed response team, fleet control plane, full endpoint sensor or cross-domain telemetry. |
| CASB / RASP / PKI / Zero Trust | Not implemented | These are separate platform programmes, not aliases for existing modules. |
| Signed .bav bundle verification / anti-rollback | Specified, not delivered | Requires canonicalization, pinned trust roots, Ed25519 verification and durable high-water marks. |

See the existing BAV bundle contract and security architecture for the qualification gates. This matrix intentionally separates *implemented primitives*, *narrow host adapters*, *starter detectors*, *specified contracts* and *not implemented* capabilities.

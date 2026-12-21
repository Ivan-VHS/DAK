# Klipot v0.2 — release and trust gate

## Verdict semantics

- `clear`: all required included scans completed successfully and returned no finding.
- `review`: at least one provider returned evidence requiring operator review.
- `blocked`: an authoritative local policy denied the requested operation. This is not automatically a malware classification.
- `unknown`: no trustworthy verdict is available, including absent providers and unknown schemas.
- `incomplete`: one or more files, directories, records or providers were skipped, unreadable, over budget or interrupted.

Unknown and incomplete evidence must never be normalized to clear. A finding may take display precedence, but scan coverage remains independently visible.

## Authority

The default posture is monitor-only. A detector, Reaper program, user interface or imported JSON report cannot grant a capability. A firewall mutation requires a separate explicit operator action, exact target confirmation, host privilege and a provider result. The portable C11 evaluator is not a packet hook or kernel driver.

This release does not automatically delete files, quarantine samples, terminate processes, isolate devices, load drivers or install network policy.

## Required checks

- Python: compile sources, run the unit and compatibility tests, verify CLI status and report-ingest smoke paths.
- C11: compile with strict warnings; run CTest; use AddressSanitizer and UndefinedBehaviorSanitizer where supported.
- Reaper: pin the language repository to a reviewed commit; run syntax/type checks and execute contract assertions.
- Filesystem: test symlink rejection, TOCTOU-sensitive opens, resource limits and incomplete-scan reporting.
- Evidence: reject malformed/duplicate JSON keys and detect hash-chain tampering.
- Firewall: test exact typed confirmation, literal address validation, dedicated rule ownership and absence of global flush operations.

## Not qualified for production claims

Klipot does not claim production HIPS/IPS, kernel prevention, inline NIPS, full NGFW/DPI, YARA compatibility, signed .bav bundle verification, secure malware execution sandbox, VSS rollback, enterprise DLP/WAF, XDR/CASB/RASP or MDR operations. Each requires its own source, provider boundary, assurance tests and platform qualification.

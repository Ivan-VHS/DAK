# DAK BAV quiet-defense integration v1

**Product:** Beelzebub AV (BAV), the unified local-first antivirus application in DAK  
**Policy ID:** dak.bav.quiet-defense.v1  
**Policy source:** DAK/security/bav_guard.rpr  
**Java decision engine:** apps/beelzebub-av/src/main/java/ai/duckos/beelzebub/QuietDefensePolicy.java  
**Status:** Java decision layer and Reaper reference contract added; privileged kernel enforcement remains unavailable.

## Purpose

BAV remains the single antivirus product. This integration does not create a second scanner or a second background daemon. The existing Java 21 application continues to own unprivileged file inspection, bounded archive analysis, optional engine orchestration, the desktop workbench, audit and reversible quarantine. Reaper owns the deterministic response policy. DAK's native C11 security core and capability authority remain the only future route to privileged enforcement.

The policy keeps detection evidence and response authority separate. A scan result cannot grant execution, silently alter files, or create ambient privileges.

## Decision model

| Evidence / result | Policy result | Effect |
|---|---|---|
| Complete scan, no local match | NO_LOCAL_MATCH | Does not claim vendor-grade cleanliness |
| Incomplete traversal, timeout, invalid policy | REVIEW_REQUIRED | No allow/deny inference from missing evidence |
| Heuristic or unsigned local indicator | REVIEW_REQUIRED | Informational finding; no automatic quarantine |
| EICAR | TEST_SIGNAL | Test marker, not a live-malware verdict |
| Fresh malicious verdict from signed feed or confirmed engine | CONFIRMED_THREAT_REVIEW | Human review before response |
| Confirmed threat + requested quarantine | QUARANTINE_REQUIRES_APPROVAL | Explicit operator approval required |
| Approval present but DAK quarantine capability absent | DENY_MISSING_CAPABILITY | Response is refused |
| Fresh confirmed evidence + explicit approval + explicit capability | USERSPACE_QUARANTINE_READY | BAV's separately validated quarantine workflow may proceed |

The Java quick-scan JSON report now contains coverage_complete, policy_action, policy_code, policy_reason and active_kernel_enforcement. Quick-scan local indicators are unsigned and therefore remain advisory. A complete scan with no local match is reported as NO_LOCAL_MATCH, not CLEAN.

## Trust and privilege boundaries

- The Java BAV process is unprivileged and does not become a privileged OS service.
- The Java policy class only returns a decision. It does not move, delete, execute, block or terminate anything.
- The Reaper module is a policy contract, not a kernel hook. Its capability input must come from DAK's capability authority, never from a Java-supplied boolean.
- Quarantine requires fresh confirmed evidence, an explicit request, explicit operator approval and an explicit DAK capability. BAV's own move, integrity and restore checks still apply.
- EICAR, heuristic matches, unsigned local indicators, malformed data, missing signatures and incomplete coverage cannot independently authorize quarantine.
- A scan result never grants permission to execute a file.
- The native C11 security foundation remains event/risk/authorization infrastructure without live file or process sensors connected to BAV.

## Build and verification

From the repository root:

```sh
./apps/beelzebub-av/test.sh
```

The BAV test suite compiles the Java application and runs the quiet-defense policy regression cases alongside existing scanner and quarantine tests. The Java policy self-test is also independently runnable from the test class output.

The Reaper source includes policy-level assertions. It must be checked with the repository's supported Reaper toolchain before being treated as compiler-verified. A successful Java test does not prove Reaper compilation or kernel enforcement.

## Not yet implemented

This integration does not provide a kernel file-system filter, pre-write interception, process execution blocking, process-memory inspection, kernel-module admission hooks, system-wide network inspection, a privileged quarantine broker, or early-boot malware scanning. The existing DAK boot path is still an experimental bring-up foundation. These capabilities require native event sources, a versioned broker ABI, an actual Reaper runtime integration path and end-to-end kernel tests.

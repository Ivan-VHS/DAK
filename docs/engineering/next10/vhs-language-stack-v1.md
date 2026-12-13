# NEXT-10 — DAK system service routing and native boundary

## Known / Inferred / Unknown

- **Known:** DAK is the operating-system repository. Application/service policy belongs to Reaper; boot, kernel, memory, processor, device and driver mechanisms belong to Pytyliki.
- **Known:** hardware and privileged operations are capability-gated; unknown foreign adapters are not executable by default.
- **Inferred:** a route registry can make ownership explicit and prevent application-level code from bypassing the native boundary.
- **Unknown:** all legacy OS service call sites and syscall tables have not yet been connected to this new route contract.

## Ten stages

| # | Stage / dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect DAK profile, system architecture, kernel/driver boundaries and security rules | Reaper/Pytyliki ownership map confirmed | Existing bootstrap duplicates; use profile as authority | High | Verified |
| 2 | Define stable service capability IDs and action classes | Each route has one approved owner | Duplicate names; reject duplicates in validator | High | Verified |
| 3 | Implement route resolution and read-only/mutating action admission | Unknown capability and operation fail closed | No syscall execution in policy code | Medium | In progress |
| 4 | Add tests for grants, adapter verification and routing | Positive/negative fixtures pass | Reaper runner may not exist in this repository CI | Medium | Ready |
| 5 | Connect application/service broker to route contract | Calls preserve request identity and diagnostics | Do not skip existing service manager | Medium | Predicted |
| 6 | Connect Pytyliki native ABI for memory/process/device primitives | Versioned ABI conformance and ownership checks | ABI mismatch must block call | Low | Predicted |
| 7 | Integrate RBAC/service identity and capability lifetime | Revocation and scoped-grant tests pass | Privilege escalation risk; least privilege | Low | Predicted |
| 8 | Verify boot, loader, scheduler and interrupt paths in emulator | Deterministic boot and syscall test matrix | Hardware target unavailable; emulator fallback | Medium | Predicted |
| 9 | Add syscall, driver metadata and memory boundary fuzz tests | Sanitizer/fuzzer corpus stable | Privileged paths require isolated test harness | Low | Predicted |
| 10 | Publish platform-specific support matrix and migration gates | No foreign driver can load without verified adapter | Legacy fallback remains read-only | Medium | Predicted |

## Boundary

The router is a policy/plan layer. It does not invoke syscalls, map MMIO, submit DMA, register IRQ handlers, load kernel modules or write devices. A native adapter must separately prove ABI, authorization and target support.

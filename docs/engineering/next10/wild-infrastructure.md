# Wild Infrastructure — DAK NEXT-10

**Scope:** DAK policy contracts for a bounded local read-only user-space service. No kernel patch, driver, MMIO, remote control plane or autonomous actuator authority.

## Known / Inferred / Unknown
- **Known:** DAK has a capability broker, service metadata and bounded dispatch policies; the existing kernel service contract explicitly does not spawn host processes.
- **Inferred:** Wild Infrastructure admission can be represented as Reaper policy and later bound to real DAK capabilities without asserting enforcement today.
- **Unknown:** final service process model, concrete kernel capability IDs, IPC ABI and hardware targets.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Define local read-only service descriptor and operation policy | Existing service/capability contracts | Positive and denied-operation vectors | Metadata may be mistaken for enforcement | High | In progress |
| 2 | Add bounded event queue admission | Stage 1 | Payload/sequence/capacity tests | Runtime dispatcher not implied | High | Ready |
| 3 | Map policy labels to real capability broker rights | Broker ABI review | Principal/resource-generation tests | Domain rights absent | Low | Predicted |
| 4 | Define IPC envelope | Stage 3 | Version/length validation | IPC transport incomplete | Low | Predicted |
| 5 | Add audit event mapping | Stages 1–4 | Ordered audit records | Protected event delivery pending | Medium | Predicted |
| 6 | Add service supervisor adapter | IPC and process model | Lifecycle/restart tests | No production service manager | Low | Predicted |
| 7 | Add backpressure and cancellation | Stage 6 | Saturation/cancel tests | Scheduler readiness unknown | Low | Predicted |
| 8 | Add device-read capability bridge | Stage 3 | Read-only host tests | Real device support platform-specific | Low | Predicted |
| 9 | Threat-model service boundary | Stable contracts | Reviewed threat model | No remote service in current scope | Medium | Predicted |
| 10 | Qualify kernel enforcement separately | Stages 3–9 | QEMU and target evidence | Kernel mechanisms incomplete | Low | Predicted |

Stage 1 policy and conformance code are implemented on the feature branch; current policy decisions must not be described as kernel-enforced permissions.

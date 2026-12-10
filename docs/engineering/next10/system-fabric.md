# NEXT-10: DAK System Fabric v1

## Goal
Deliver a provider-independent C11 system accounting/policy library with regression coverage. Keep physical writes, remote dispatch and privileged CPU state restore out of scope until platform adapters exist.

## Known / Inferred / Unknown
- **Known:** DAK root uses C11 for native system libraries, CMake and CTest. Existing processor-control contracts already capability-gate privileged operations.
- **Inferred:** Generic telemetry samples and policy calculations can be implemented safely as bounded host-testable C.
- **Unknown:** Actual sensor coverage, board stack-up, CPU checkpoint ABI, supported GPU/PCIe topology, cloud provider and power-controller capabilities on target machines.

## Rolling stages

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect DAK architecture, processor contracts and build rules. | Read AGENTS, NEXT-10, language profile, processor C and CMake. | If a contract is absent, retain host-only layer. | High | Verified |
| 2 | Define bounded public C11 API and units. | Header covers checkpoints, thermal samples, exponent plan, copper model, PCB loss, device budget, boost, fairness, debug log and accumulators. | Avoid unsupported electrical claims. | High | Verified |
| 3 | Implement checked arithmetic and policy core. | Compile implementation under strict C11 warnings. | Overflow and signed arithmetic; reject invalid values. | High | Verified |
| 4 | Add regression and negative tests. | Verify each public operation and denied/overflow/budget paths. | Host tests cannot prove hardware behavior. | High | Verified |
| 5 | Integrate a dedicated CMake target and CTest. | Configure/build/CTest fixture using the same target layout. | Full repository checkout may be unavailable. | Medium | Verified (fixture) |
| 6 | Document formulas, units, capabilities and non-goals. | Review SYSTEM_FABRIC_V1.md for hardware/cloud boundaries. | Inputs are models, not certifications. | High | Verified |
| 7 | Upload feature branch and inspect remote contents. | Fetch branch files and verify expected text, paths and commit head. | Connector/API errors; avoid damaged writes. | Medium | In progress |
| 8 | Run remote CI / full repository build. | CI compiles dak_system_fabric and executes dak-system-fabric-contracts. | Requires GitHub Actions runner. | Medium | Predicted |
| 9 | Add real sensor/board/CPU adapters only against target evidence. | Adapter conformance, quiescence, permissions, fail-closed tests and hardware-in-loop evidence. | Missing hardware/driver; keep adapter absent. | Low | Predicted |
| 10 | Review integration and merge proposal. | Clean diff, test evidence, adapter limitations and reviewer approval. | Branch protection/review requirements. | Medium | Predicted |

## Verified local evidence
- Strict standalone C11 compile and contract test passed.
- AddressSanitizer and UndefinedBehaviorSanitizer run passed with leak detection.
- Minimal CMake configure, build and CTest passed.
- Full repository build and physical hardware tests were not run.

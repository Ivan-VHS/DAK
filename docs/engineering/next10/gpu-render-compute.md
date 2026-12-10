# NEXT-10 — DAK GPU Render & Compute

## Known / Inferred / Unknown
- Known: DAK uses C11 at its OS/native layer and Reaper as its portable policy language.
- Known: docs/REAPER_VHS_GPU_V1.md describes GPU memory/thermal policy but does not implement a driver or Vulkan runtime.
- Known: driver and DMA policy must remain behind explicit capability grants.
- Inferred: a host-testable callback HAL is the smallest honest native boundary before vendor SDK adapters exist.
- Unknown: which vendor drivers, API SDKs and devices are available for integration tests.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Versioned C11 HAL/RHI ABI | Existing native library pattern | ABI validation tests | Pin sizes/version | High | In progress |
| 2 | Resource lifecycle and barriers | Stage 1 | Invalid IDs/state transitions rejected | Device-loss fail-closed | High | Ready |
| 3 | Command queues, dispatch/draw and fences | Stage 2 | Ordered queue/fence tests | Backend stale fences | High | Ready |
| 4 | Shader and RT callback boundaries | Stage 1 | DXIL/SPIR-V and RT capability tests | No RT driver in test host | Medium | Ready |
| 5 | Swap-chain and presentation checks | Stage 1 | HDR/V-Sync/VRR matrix | Per-output support varies | Medium | Ready |
| 6 | Reaper policy integration | Reaper contract fixture | Tree-walk and VM execution | Runtime syntax gaps | Medium | Ready |
| 7 | DAK CMake/CTest integration | Native library targets | C11 compile and CTest | Environment may lack compiler | High | Ready |
| 8 | DX12 backend adapter | Windows SDK/qualified driver | GPU integration tests | Hardware unavailable; blocked | Low | Predicted |
| 9 | Vulkan backend adapter | Loader/headers/qualified driver | GPU integration tests | Device feature variability | Low | Predicted |
| 10 | Advanced features/performance qualification | Stages 8–9 | Hardware evidence for streaming, VRS, RT, encode, PSO and timing | Do not overclaim | Low | Predicted |

## Current execution boundary
Stages 1–7 are the intended deliverable subject to repository CI. Stages 8–10 require actual backend SDKs, drivers and qualified target hardware.

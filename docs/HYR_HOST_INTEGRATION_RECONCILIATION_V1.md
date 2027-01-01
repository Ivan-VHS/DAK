# Duck host / HYR integration reconciliation v1

**Host owner:** Duck OS (repository slug: DAK)  
**Engine owner:** HopeYouRise / HYR  
**Contract owner:** Reaper  
**Privilege boundary:** user space

## Integration decision

HYR is a standalone bounded C17 runtime. Duck owns the platform services required to run it: session authority, monotonic clock source, input acquisition, window/surface lifecycle, GPU/device providers, process lifetime and capability checks. HYR does not become a kernel subsystem and must not access devices directly.

## Host transaction

1. Resolve an active process/session and validate its session generation and authority epoch.
2. Acquire a monotonic timestamp from the platform clock provider.
3. Obtain a bounded, ordered input batch. Each device identity is generation-qualified; focus loss and device replacement invalidate held state.
4. Validate and submit the input batch to the one authoritative world owner.
5. Advance the fixed-step runtime within its configured catch-up budget.
6. Lease a caller-owned render surface and validate width, height, pitch, pixel format and total byte capacity before writing.
7. Present through the host window/compositor provider; handle surface loss and device reset explicitly.
8. Record the provider result and source revision in a session receipt.

The host must not partially consume an input batch or advance a render cursor when capacity checks fail. A stale session or authority epoch must stop the transaction before simulation/presentation side effects.

## Existing implementation references

The source repository already records HYR host contracts and a dedicated host service. Preserve these canonical source locations and their current licensing controls:

- include/dak/hyr/host.h
- include/dak/hyr/engine_adapter.h
- native/services/hyr_host/hyr_host.c
- native/services/hyr_host/engine_adapter.c
- contracts/hyr/host-api.v1.json
- contracts/hyr/integration.v1.json
- docs/HYR_USER_SPACE_INTEGRATION_V1.md

This reconciliation note does not duplicate those code files or grant external redistribution permission. The existing DAK LICENSE states that original repository content has no general reuse license.

## Qualification gates

- ABI version and structure-size checks at every boundary.
- Session generation and authority epoch checked before input, simulation and present.
- Ordered input sequence, device generation and focus-loss tests.
- Surface bounds, resize, suspend/resume, device-loss and present-failure tests.
- No privileged operation initiated by HYR.
- Standalone C17 build must pass without Duck headers or libraries.
- Target-specific frame-time and memory measurements must be collected before release claims.

## Evidence status

This document is a design reconciliation and acceptance contract for Duck host integration. It does not claim that a device provider, compositor, GPU backend or end-to-end HYR game session was executed by this change.

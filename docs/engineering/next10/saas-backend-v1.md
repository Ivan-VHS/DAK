# NEXT-10 — DAK tenant service boundary

1. Inspect Reaper/Pytyliki ownership and current DAK capability broker — completed from source review.
2. Define tenant-bound task principal and resource descriptors — additive Reaper policy.
3. Bind identity to current task generation — stale generation rejected.
4. Require explicit capability grant — IDs alone never authorize.
5. Add role/action matrix — positive and viewer negative fixture.
6. Deny privileged MMIO/DMA/driver/firmware/raw-network effects — regression fixtures.
7. Integrate with native DAK capability broker only after process identity plumbing is complete — native enforcement gate.
8. Add reference-runtime conformance workflow — exact pass marker.
9. Add QEMU integration fixtures when task/process boundary exists — real-kernel gate.
10. Reconcile syscall/DABI64 integration — versioned ABI review.

Known: current DAK core MVP has Reaper policy contracts and a native capability ledger, but kernel/process/syscall enforcement remains incomplete. Inferred: generation-bound tenant context can be mapped to DAK task and resource generations. Unknown: final process handle representation and completed ring-3 task boundary.
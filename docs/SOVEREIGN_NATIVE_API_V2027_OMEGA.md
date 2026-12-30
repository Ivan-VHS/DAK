# Sovereign Native API v2027.Ω — DAK implementation baseline

This document binds RPR v2027.Ω to DAK-owned OS mechanisms. It does not
treat the specification's ~850-symbol target surface as proof that every
operation has a kernel implementation.

## Ownership split

- DAK owns physical memory, kernel scheduling, syscall enforcement,
  capability authority, device and desktop integration, and OS-specific
  adapters.
- Reaper owns the programming language, general runtime, portable API
  declarations, and language-side conformance tooling.
- Reaper host requests enter DAK only through a versioned host/ABI boundary.
  They must not bypass DAK's capability ledger, syscall policy, or operation
  authorization.

## First executable slice

The DAK conformance test joins two existing mechanisms:

1. dakos_frame_allocator allocates and releases aligned physical frame
   ranges while maintaining the free/allocated/reserved accounting invariant.
2. The DAK-owned Reaper SystemHost ABI checks ABI version, registered
   operation, required capability, bounded buffers, and adapter result before
   dispatch. The test exercises a clock operation, verifies a denied GPU
   submission does not reach the adapter, and rejects an unsupported ABI.

The actual kernel scheduler already has a separate fixed-capacity
duck_sched_* implementation. The desktop compositor is a native
Wayland/wlroots process with its own rendering/provider boundary; it is not
replaced by a language-level renderer.

## API-family mapping and maturity

| Proposed family | DAK-owned mechanism | Current status |
|---|---|---|
| mem_* | Physical frame allocator, buddy allocator, page tables/address-space layer, page ownership | Allocation and mapping foundations exist; the proposal's complete mem_seal / mem_unseal / mem_probe contract still needs an explicit protection/permission ABI and tests |
| sched_* | duck_sched_* and the DAK SystemHost thread/sync operation catalogue | Kernel task scheduling exists; OS-thread lifecycle, scheduler groups, affinity policy and barriers are not all equivalent to the proposed API |
| io_* | DAK SystemHost filesystem operations and bounded native system adapters | Versioned host boundary exists; durable flush, exact-read atomicity and mandatory access-control semantics depend on the actual provider |
| net_* | DAK SystemHost network operations plus kernel network stack/firewall | Socket and network foundations exist; TLS 1.3/QUIC and all retry/framing semantics require qualified providers |
| ui_* | Native DAK desktop compositor, desktop core and GPU runtime | OS compositor/provider exists; it is not automatically a direct implementation of every Reaper UI drawing call |
| tensor_* / infer_* | DAK Compute Fabric and qualified CPU/GPU providers | Compute-provider infrastructure exists; model loading, deterministic inference and NPU execution need per-provider evidence |
| crypto_* | Capability-gated host operations and kernel security boundaries | The operation catalogue is not FIPS 140-3/CNSA certification or proof of Ed25519/P-384/AEAD coverage |
| flow_*, dist_*, consensus_* | Service registry, queues and network primitives | Building blocks only; exactly-once pipelines and Raft/Paxos are not declared implemented by this baseline |
| txn_*, audit_* | Capability ledger, event journal and system-service catalogue | These are not an ACID double-entry ledger or a verified immutable regulatory audit chain |

The separate system-runtime catalogue (operations 111–130) records adapter
requirements and validator maturity. A successful authorization/preflight
check does not mean an operation has a live dispatcher. Native-service catalog
entries marked as provider-backed or contract-only remain so until the
provider is installed, qualified, and tested.

## Conformance command

Configure with BUILD_TESTING=ON, then build and run the
dak-sovereign-native-api-bootstrap CTest target. This first slice validates
the physical-frame and capability-gated host boundaries; it does not claim
that all API families have shipped.

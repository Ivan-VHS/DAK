# DuckOS DABI64 Desktop Host v1

**Status:** host-side IPC framing and capability-broker core implemented; kernel transport, process isolation and window/display services remain separate implementation gates.

## Boundary

DuckOS owns privileged transport and enforcement. Reaper supplies deterministic policy decisions and the capability-gated System Runtime operation catalogue. This library is a C11 protocol/broker core that a trusted kernel or native desktop host can embed. It does not create kernel tasks, map user pages, open a device, render a frame or start an external process.

The C library is independent of Qt and browser code. Mora can become a client of the same wire contract after the native host is present; its current Qt application remains a host-OS desktop app.

## DABI64 Desktop IPC v1 wire header

All fields are little-endian and fixed-width. Untrusted bytes must never be cast directly to a C structure.

| Offset | Width | Field |
|---:|---:|---|
| 0 | 4 | Magic DIPC |
| 4 | 2 | Major version (1) |
| 6 | 2 | Minor version (0) |
| 8 | 2 | Header size (48) |
| 10 | 2 | Flags (only ACK_REQUIRED is defined) |
| 12 | 4 | Message type |
| 16 | 4 | Payload length (maximum 64 KiB) |
| 20 | 8 | Per-connection sequence |
| 28 | 8 | Authenticated session ID |
| 36 | 4 | Object ID |
| 40 | 4 | Object generation |
| 44 | 4 | Reserved; must be zero |

The receiver supplies expected sequence and session ID from authenticated connection state. The parser rejects replays, gaps, stale sessions, unknown versions, unknown flags, nonzero reserved bits, malformed object generations and type-specific payload-size violations. It does not allocate memory and returns a borrowed payload view into caller input.

Window/surface object IDs are allocated by the host, never selected by an untrusted client. Object messages carry a generation so a stale handle cannot alias a later object that reuses an ID.

## Bounded event queue

The event queue is a fixed 64-entry ring with 256-byte event payloads, monotonic sequence validation and explicit backpressure. A failed push leaves queue state unchanged. A pop with an undersized destination does not consume the event. There is no unbounded heap growth.

## Capability broker

The broker binds grants to the transport-authenticated tuple of process ID, process generation and session ID. A transport adapter supplies the peer lookup callback using a trusted kernel IPC endpoint or operating-system peer credentials. The protocol payload never supplies a PID, role, trust bit or authority mask. Only an authenticated system peer with administrative desktop authority can issue or revoke grants.

Each grant has narrow rights, optional exact resource ID/generation scope, bounded expiry (maximum 24 hours), process-generation/session binding and explicit revocation. Before issuing a new grant, the broker sweeps every expired lease and recomputes the active count, so stale entries cannot skew accounting or permanently exhaust the fixed grant table. The broker fails closed for unknown connections, stale process generations, cross-session use, expired grants, insufficient rights and resource mismatches. A token ID is not a cryptographic bearer credential; authorization always rechecks authenticated connection identity.

The broker is single-dispatch-thread state; the containing service must serialize mutations. The identity callback is part of the trusted computing base. Passing a fake identity provider or exposing the broker issuer API to an untrusted client invalidates the security boundary.

## Verification

- duckos-desktop-ipc: valid frame decode, exact sequence/session checks, malformed header rejection, object-generation validation, payload shape checks, event queue order and backpressure.
- duckos-desktop-capability-broker: system-only issue/revoke, least-rights decisions, process-generation binding, session binding, exact resource scope, expiry and revocation.

## Remaining native integration gates

1. Wire transport into a process-owned kernel endpoint after DABI64 process/handle ABI exists.
2. Implement a kernel-authoritative peer identity provider and store grants in the trusted broker service; do not accept caller-supplied identity fields.
3. Connect Reaper desktop System Runtime operations to this host using versioned typed payloads and policy decisions.
4. Implement transactional window/surface state and a native software compositor; add display/input providers behind narrow driver interfaces.
5. Add user-mode process isolation before exposing input, notification, surface or session capabilities to applications.

This PR is the message and grant core only. It is not claimed to be kernel-enforced until identity provider, IPC endpoint and process boundary are implemented and target-tested.

## Host hardware and local inference extension

The native Qt host adapter adds Windows GPU/NPU telemetry, a limited device/driver manager with selected-device signed INF installation and Windows rollback, XInput/DirectInput controllers, WASAPI endpoint routing and local ONNX model execution. These functions run in the host process and are not kernel drivers.

Reaper System Runtime now declares separate capability-gated DABI64 operation IDs for GPU telemetry, gamepad enumeration/vibration, driver inventory/state, audio endpoint/stream routing and AI model inspection/inference. The frame codec and host-side queue tests accept these new operation IDs.

**Kernel boundary:** the current DAK kernel still has no ring-3 address-space/process ABI or syscall-backed desktop endpoint. The cooperative process scheduler executes kernel functions with kernel stacks. Therefore the new operation catalogue and in-memory queue are host/protocol foundations, not a kernel-owned desktop session. A kernel-owned shell still requires user-mode paging and privilege transition, kernel-attested task identity, handle tables, syscall dispatch, compositor surfaces and QEMU evidence.
## Capability mapping

The native shell's Windows operator-confirmation dialogs are separate from the authorization contract. The future DABI64 transport must authenticate the peer, resolve its capability handles in the desktop broker, then translate the granted operation rights into Reaper System Runtime capability bits. Read-only discovery never implies device mutation.

| Operation | Desktop broker grant | Reaper System Runtime capability |
|---|---|---|
| GPU/NPU telemetry | `DUCKOS_DESKTOP_CAP_GPU_TELEMETRY_READ` | `REAPER_SYSTEM_CAP_DESKTOP_GPU` |
| Driver/device inventory | `DUCKOS_DESKTOP_CAP_DRIVER_INSPECT` | `REAPER_SYSTEM_CAP_DESKTOP_DRIVER_INSPECT` |
| Driver/device enable or disable | `DUCKOS_DESKTOP_CAP_DRIVER_CONTROL` | `REAPER_SYSTEM_CAP_DESKTOP_DRIVER_ADMIN` |
| Gamepad enumeration | `DUCKOS_DESKTOP_CAP_INPUT_READ` | `REAPER_SYSTEM_CAP_DESKTOP_INPUT` |
| Controller vibration | `DUCKOS_DESKTOP_CAP_GAMEPAD_RUMBLE` | `REAPER_SYSTEM_CAP_DESKTOP_GAMEPAD_RUMBLE` |
| Audio endpoints and DAK-owned PCM routing | `DUCKOS_DESKTOP_CAP_AUDIO_ROUTE` | `REAPER_SYSTEM_CAP_DESKTOP_AUDIO_OUTPUT` |
| Local AI model inspection and inference | `DUCKOS_DESKTOP_CAP_AI_INFERENCE` | `REAPER_SYSTEM_CAP_DESKTOP_AI_INFERENCE` |

Broker grants are scoped to process ID, process generation, session, expiry, and optional resource generation. A broker grant is not supplied by an untrusted DABI64 payload; peer identity and grant resolution must come from the kernel-owned IPC endpoint.
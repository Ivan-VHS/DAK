# DAK ANTHEM — Linux mobile architecture v1

**Product:** DAK ANTHEM  
**System prefix:** `dak-anthem` / `anthem-`  
**IPC:** AnthemBus  
**Target class:** arm64 mobile device, exact target not yet selected  
**Status:** architecture track opened; AnthemBus protocol core implemented; no bootable image

## 1. Product boundary

This architecture describes a Linux-based mobile operating-system track with its own kernel/device bring-up, trusted boot chain, Linux user-space services, package runtime and shell. It does not redefine the existing Android companion app or the PWA as an operating system. The current DAK kernel is an x86_64 Stage-1 bare-metal path; it is not the Linux arm64 kernel proposed here.

The goal is an independent mobile stack without Android Runtime, AOSP Java frameworks or mandatory cloud services. Linux is the kernel boundary; DAK-owned services and policy remain local to the device. Hardware-dependent behavior is enabled only when a device provider supplies real evidence.

## 2. Six-layer system architecture

| Layer | Responsibility | Required components | Current evidence |
|---|---|---|---|
| 1. Boot trust | Boot ROM/PBL, vendor bootloader, signed kernel/DTB/initramfs, verified system root | U-Boot or device-specific Qualcomm/MediaTek chain, signed boot artifacts, dm-verity/AVB-equivalent trust chain | No arm64 phone target or mobile boot artifacts |
| 2. Linux kernel | CPU scheduling, memory pressure, process isolation, filesystems and device drivers | EAS where supported, cgroups v2, PSI, zRAM, namespaces, seccomp-BPF, Landlock, EROFS, F2FS/fscrypt | No Linux kernel source/configuration or arm64 boot verification in this track |
| 3. Hardware bridge | Stable APIs over graphics, audio, radio, camera, input and power hardware | DRM/KMS, Mesa, PipeWire, modem/radio, BlueZ, input and device-specific vendor bridge | No mobile HAL/provider is qualified |
| 4. System services | PID 1, local IPC, authorization, compositor, power/context/update daemons | `anthem-init`, `AnthemBus`, `anthem-compositor`, `anthem-guard`, `anthem-power`, `anthem-context`, `anthem-update` | AnthemBus v1 protocol/transport core only; no daemons |
| 5. SDK and runtime | Signed `.anthem` packages, app sandbox, APIs and optional Wasm host | `libanthem`, manifest schema, signature verifier, namespace/Landlock/seccomp policy, package runtime | Not implemented in the Linux OS track |
| 6. Shell and apps | Launcher, SystemUI, focus/calm modes and first-party mobile apps | Launcher, phone/messages, files/vault, settings, store and accessibility flows | Existing PWA/Android shell is a separate companion/preview, not this layer's native Linux implementation |

### 2.1 Intended service graph

The eventual early-user-space order is: verify and mount system storage; mount `/proc`, `/sys`, `/dev` and `/run`; establish protected persistent/user-data mounts; start the bus endpoint; start authorization and power/context services; bring up the compositor/input stack; then start the launcher and app runtime. Required/optional service dependencies, restart budgets, readiness checks and shutdown ordering must be represented as a versioned service manifest before PID 1 is implemented.

No shell command string is an acceptable service definition. Executables, arguments, environment, capabilities, restart policy and resource budgets must be typed and bounded. Unknown dependencies or cycles must prevent startup rather than being silently ignored.

## 3. AnthemBus v1 — native protocol boundary

The current library lives in `include/dak_anthem_bus.h` and `src/anthem_bus.c`.

### 3.1 Wire header

Every packet is one `AF_UNIX`/`SOCK_SEQPACKET` record. The header is exactly 40 bytes and all integer fields use network byte order:

| Offset | Bytes | Field | Rule |
|---:|---:|---|---|
| 0 | 4 | Magic `ATMB` | Exact match |
| 4 | 1 | ABI major | `1` |
| 5 | 1 | ABI minor | `0` for this implementation |
| 6 | 2 | Header size | Exactly `40` |
| 8 | 4 | Frame flags | Exactly one of request, response or event |
| 12 | 4 | Payload length | `0..16384` bytes |
| 16 | 8 | Request ID | Non-zero for request/response; zero for event |
| 24 | 8 | Session epoch | Non-zero; stale-epoch policy is checked by the host |
| 32 | 4 | Capability ID | One known capability ID; never a wildcard |
| 36 | 4 | Reserved | Must be zero |

The body is opaque to the framing library and is intended to carry a versioned CBOR object. The receiver must perform canonical/schema validation before using body fields. The current library deliberately does not pretend that framing validation is CBOR validation.

Capability IDs 1–7 correspond to the existing DAK ANTHEM companion contract: system identity read, session status, processor snapshot, evidence inspection, offline asset render, bounded math evaluation and bounded Reaper policy evaluation. This allowlist is an identifier registry, not an automatic grant.

### 3.2 Identity and authorization

On Linux, `dak_anthem_bus_get_peer_identity()` obtains PID, UID and GID through `SO_PEERCRED`. The receiving service must bind that identity to a local grant table and call the exact-match authorization path before dispatch. A grant is valid only for the same UID, capability ID and session epoch and before its non-zero monotonic expiry time. The grant table is bounded to 64 entries. Missing, expired, overlarge or mismatched grants are denied.

`SO_PEERCRED` identifies the peer; it does not decide whether the peer is trusted. The daemon, broker policy source, protected socket directory and grant lifecycle remain to be implemented. The library does not create a listening socket, manage client sessions, dispatch methods or persist grants.

### 3.3 Transport limits

- One complete frame per sequenced-packet message; stream framing is not supported by this API.
- Maximum body: 16 KiB; maximum packet: 16 KiB + 40 bytes.
- No pointers or shared-memory addresses cross the wire.
- Larger media/frame/audio payloads need a future explicit, generation-bound handle or kernel-backed buffer transport with a separately reviewed ownership and lifetime contract.
- No arbitrary shell, dynamic library loading, package installation, firmware write or driver operation is exposed by AnthemBus v1.

### 2.2 Service manifest and lifecycle policy

A versioned JSON contract is defined in [`contracts/service-manifest.v1.schema.json`](contracts/service-manifest.v1.schema.json); its DAK-owned Reaper policy is [`policy/service_manifest.rpr`](policy/service_manifest.rpr). The manifest descriptor is:

`[id, executable_path, enabled, importance, restart_limit, restart_window_ms, shutdown_timeout_ms, readiness_timeout_ms, memory_limit_bytes, queue_capacity, dependency_ids]`.

The current policy rejects malformed descriptors, duplicate IDs, unknown/self/duplicate dependencies, more than 64 services, more than 16 dependencies per service or more than 256 dependency edges. It checks finite restart limits (0–10), restart windows (1–300 seconds), bounded shutdown/readiness deadlines (1–30 seconds), memory limits (1 MiB–1 GiB) and queue capacity (1–256). It reuses the existing Reaper kernel dependency-graph validator and existing init/supervisor decision contracts.

The policy emits a dependency-first startup order and pure decisions for start, restart, readiness and shutdown. It does **not** create processes, interpret executable strings through a shell, mount filesystems, set cgroups, grant capabilities or kill tasks. The JSON schema is the external manifest shape; the Reaper contract is the second semantic gate. Native supervisor implementation remains a later stage.

## 4. Security and resource principles

These are design requirements, not claims that the controls are already active:

- Minimize privileges; grant narrowly scoped capabilities and expire them.
- Separate PID, mount, network, user and cgroup namespaces as supported by the kernel; use seccomp-BPF and Landlock for app restrictions.
- Bound frame/body sizes, queue lengths, process counts, CPU time, memory and network budgets.
- Validate external files and packages before parsing; reject traversal paths, special files, malformed manifests and unsupported ABI versions.
- Keep sensor, file, location and message data local unless a user explicitly exports it.
- Record security-relevant access events without storing sensitive payloads in the audit log.
- Treat unavailable measurements as unavailable, not zero; keep provider, timestamp, units and validity/evidence state attached to every measurement.

## 5. Storage and atomic update proposal

The source architecture proposes logical A/B roles for boot, device tree and system images, plus vendor, protected persistence and encrypted user data. Names such as `anthem_boot_a`, `anthem_system_b` and `anthem_userdata` are logical labels only; they are not a universal Android/UEFI/Linux partition layout. The physical map must be derived from a selected target's bootloader, GPT/eMMC/UFS layout and recovery tooling.

The desired update sequence is: verify signed metadata and all payload hashes; write only the inactive slot; verify written data; mark it trial-bootable with bounded boot attempts; boot the trial slot; confirm health only after required services pass; otherwise roll back to the previous known-good slot. The exact boot-control mechanism, rollback counter, dm-verity root hash, signing key custody and power-fail behavior remain target-specific and unimplemented here.

`.anthem` package signatures and system-image signatures are separate trust domains. Production private keys must remain outside the repository and CI logs, preferably in protected signing infrastructure. A local development key is not a production release key.

## 6. Thirteen system capabilities from the product specification

All thirteen remain product requirements. The table records what is currently evidenced, rather than promoting an architecture description into an implementation claim.

| Capability | Intended behavior | Current Linux OS status |
|---|---|---|
| Contextual quiet mode | Sensor/Wi-Fi/Bluetooth/calendar rules with 3–5 minute hysteresis | Not implemented; no mobile sensor/radio provider |
| Undo buffer for outgoing messages | Local 5–10 second outbox delay with cancel | Not implemented; no native phone/SMS/mail client |
| Battery/network background quotas | Per-app CPU and byte budgets, deferred low-priority work | Not implemented; current companion render budget is only a UI hint |
| Virtual “ghost folders” | Collections by links, without file duplication | Not implemented; no Linux file index/database service |
| One-thumb mode | Compositor-aware lower reachability zone | Companion preference only; no Linux compositor |
| Live permission/tracker monitor | Audit protected resource calls and revoke grants | Not implemented; no system authorization daemon |
| Focus capsule | Priority contacts and repeat-call policy | Timed focus exists only in the PWA preference layer; no telephony integration |
| Offline OCR/translation | Local text extraction and translation | Not implemented; no model/runtime packaging |
| Spectral eye-comfort mode | Smooth display color adaptation to light/time | Not implemented; no sensor/display pipeline |
| Safe sandbox for packages/links | Temporary isolated execution and network policy | Not implemented; no `.anthem` runtime or sandbox |
| Deep sleep for unused apps | Freeze processes and defer triggers after inactivity | Not implemented; no Linux app lifecycle manager |
| Subscription ledger | Local subscriptions and renewal reminders | Not implemented; no native finance/subscription service |
| Low cognitive-load mode | Simplified shell, reduced badges and larger typography | Companion accessibility preferences only; no system-wide profile |

## 7. Bring-up and release gates

### Gate A — target definition

Record exact model/codename, SoC, board revision, boot ROM/bootloader chain, unlock/recovery state, display/touch/power components, vendor kernel and firmware source availability/licences, modem/GPU/camera/audio interfaces and a tested unbrick procedure.

### Gate B — Linux boot foundation

Build or qualify the kernel and DTB for that exact target, verify signed boot artifacts and boot arguments, create a minimal initramfs, validate root mounting, then run the earliest userspace under serial/log capture. A generic `qemu-system-aarch64` boot is useful only after the matching kernel and machine profile exist; it does not prove phone compatibility.

### Gate C — core userspace

Implement and test `anthem-init`, the AnthemBus daemon/listener, grant lifecycle, service dependency manager and bounded logging. Then add `anthem-guard`, `anthem-power`, `anthem-context` and update metadata/rollback contracts.

### Gate D — hardware and experience

Integrate display/touch/input, audio, Wi-Fi/Bluetooth, modem/telephony, camera and power providers one device at a time. Add compositor and shell only after input, display and lifecycle contracts are stable. Unknown proprietary drivers remain isolated behind a documented bridge; unsupported device functions stay unavailable.

### Gate E — packages and updates

Implement `.anthem` manifest validation, signature verification, sandbox policy, user-mediated permissions, A/B update state machine, recovery and signed build provenance. Test interrupted writes and failed trial boots in a controlled emulator/device lab.

### Gate F — physical install/release

A release requires reproducible images, signed metadata, verified-boot root of trust, tested rollback, SHA-256/SBOM/provenance, device compatibility matrix, physical smoke tests and an owner-approved recovery procedure. No universal `dd` or `fastboot` command is valid across arbitrary phones.

## 8. Current implementation record

**Implemented:** C11 frame codec, strict envelope validation, capability-grant evaluation, Linux peer-credential extraction, `SOCK_SEQPACKET` send/receive and host regression tests; versioned service-manifest schema plus Reaper service graph/lifecycle policy and Reaper conformance tests are committed, awaiting the branch CI result.

**Verified locally:** GCC 14.2 C11 Debug build; CTest 1/1 passed; AddressSanitizer + UndefinedBehaviorSanitizer build; CTest 1/1 passed.

**Not verified:** Reaper source/test execution for the newly added manifest policy until CI reports; Android NDK build of this new OS core, AArch64 cross-build, service daemon, PID 1 behavior, QEMU arm64 boot, hardware/driver integration, system image, A/B update or physical installation.

**External blocker:** no phone model/SoC/board revision or boot/recovery contract has been selected. The generic image/flash scripts in the incoming note are not present in this repository and were not run.

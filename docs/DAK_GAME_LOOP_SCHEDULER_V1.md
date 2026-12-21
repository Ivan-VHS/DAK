# DAK game-loop scheduler and game profile v1

**Status:** Reaper policy contract and conformance suite; native KAPI execution pending.  
**Policy domain:** `dak.sched`  
**Profile:** `dak.game-profile.v1`

## Architecture and ownership

The scheduler is a Reaper user-space policy service. It validates a declarative profile, compares it with versioned topology, derives a candidate CPU set, evaluates frame telemetry and emits apply/restore plans.

- **Reaper policy:** profile validation, resource admission, affinity planning, frame-tail hysteresis, fallback and restoration decisions. It does not execute context switches, pin threads, reserve VRAM or program devices.
- **Pytyliki native provider:** authenticated KAPI transport, caller/capability validation, affinity and quota enforcement, device/memory mechanisms, durable before-state and applied-state reporting.
- **Kernel:** primitive enforcement and authoritative execution results; game-specific policy remains outside the kernel.
- **Desktop/Mora:** user consent, profile selection and display of authenticated status. No direct kernel access or privileged localhost bridge.
- **Pytyliki/OPlague:** hardware inventory, topology and diagnostic measurements within declared provider authority.

The existing `duckos/gaming/session.rpr` remains authoritative for trusted process membership, session transitions, task admission, notification policy and reversible-profile gates. The 66-rule gaming catalogue is not duplicated or renumbered.

## Canonical files

- `contracts/gaming/dak.game-profile.v1.json`
- `schemas/gaming/dak.game-profile.v1.schema.json`
- `schemas/gaming/dak.hardware-topology.v1.schema.json`
- `schemas/gaming/dak.frame-telemetry.v1.schema.json`
- `services/game-loop-scheduler/profile_loader.rpr`
- `services/game-loop-scheduler/affinity_planner.rpr`
- `services/game-loop-scheduler/budget_guard.rpr`
- `services/game-loop-scheduler/kapi_bridge.rpr`
- `services/game-loop-scheduler/dak_sched_daemon.rpr`
- `tests/reaper/game_loop_policy_tests.rpr`

## Profile invariants

The profile expresses intent, not applied state. Runtime status, provider response, applied capabilities and restoration result belong in a separate status envelope. The profile intentionally has no mutable `lifecycle.status`.

1. `frame_budget_us = floor(1,000,000 / target_fps)`.
2. `max_p99_frametime_us >= frame_budget_us`.
3. `max_p0_1_frametime_us >= max_p99_frametime_us`.
4. Critical roles are unique members of render, physics, input and audio.
5. `cap-cpu` requires a non-zero aggregate background cap.
6. Explicit consent and restoration on exit are mandatory; fallback is `workstation`.
7. Missing optional capabilities degrade explicitly. Missing mandatory apply/restore capability blocks activation.

Reaper checks the exact frame-budget arithmetic and cross-field relationships; JSON Schema validates structure and scalar ranges. Memory and I/O fields are requests, not guarantees. VRAM prefetch is not a reservation. Device controls are applied only by trusted capable native providers. Zero means no override request.

## Topology input

`dak.hardware-topology.v1` records a positive topology generation, monotonic capture time, provider ID and version, authority, architecture and bounded logical CPU records. A normalized Reaper tuple is:

`[schema, generation, captured_monotonic_ns, provider_id, provider_version, authority, architecture, logical_cpus]`

Each CPU record is `[logical_id, core_id, core_type, online, capacity]`. Core types are performance, efficiency or standard. DAK does not infer P/E classification from vendor names or CPU numbering. Only `native-verified` topology may authorize a native affinity request. A read-only inventory is diagnostic only. If no online performance-core set exists, placement degrades to soft placement rather than aborting the session.

The planner assigns a candidate shared logical CPU set to each requested critical role. This is not a dedicated-core guarantee.

## Frame telemetry and control

`dak.frame-telemetry.v1` carries session ID, monotonic sequence and timestamp, provider ID/version, validity, sample count, frame duration, p99, 0.1%-low-equivalent tail duration and shader compilation stall. The normalized Reaper tuple is:

`[schema, session_id, sequence, captured_monotonic_ns, provider_id, provider_version, sample_count, frame_time_us, p99_frametime_us, p0_1_frametime_us, shader_compile_stall_us, validity]`

Here `p0_1_frametime_us` means rare worst-tail frame duration associated with 0.1%-low performance, not a fast 0.1st-percentile frame. Unknown measurements stay null/unavailable, never zero. Only fully valid windows with at least 1,000 samples can advance hysteresis. A window must match the active session and have a sequence newer than the last accepted sequence.

- Three consecutive windows in which the representative `frame_time_us` exceeds `frame_budget_us`, or either tail metric exceeds its limit, recommend `gaming → cap-cpu`.
- Three further violations while degraded recommend `cap-cpu → workstation`.
- Five consecutive recovery windows at or below 85% of both tail thresholds recommend one step toward `gaming`.
- Partial, unavailable, undersized, cross-session or stale windows are observation-only.
- Shader compilation stalls are diagnostic evidence; they do not independently trigger affinity changes.

All transitions are recommendations. Apply requires consent, a pre-change snapshot, native capabilities and a reversible restore path.

## KAPI boundary

Recognized capabilities are `sched.profile.apply`, `sched.profile.restore`, `sched.affinity.apply`, `sched.background.policy`, `sched.background.cap`, `memory.vram.prefetch`, `io.direct-queues`, `irq.coalescing`, `input.polling` and `network.qos`.

Apply requires a valid profile/session, pre-change snapshot, explicit consent, mandatory apply and restore capabilities, and an affinity plan derived from the current topology generation. Missing optional capabilities are reported as degradation. Restoration is separate and is accepted only in `restoring` state with a valid snapshot and restore capability.

The Reaper bridge emits `PLAN_ONLY`, not an actual KAPI command. The native provider must authenticate caller identity, validate ABI/capabilities, revalidate topology generation, execute idempotently, persist before-state, return authenticated applied state and confirm restoration.

A future `dak.sched.status.v1` response should contain session/profile IDs, generation, mode, decision, topology generation, telemetry sequence, requested/applied/unsupported capabilities, degradation reasons, snapshot ID, restore result, provider ID, monotonic update time and evidence validity. This is a target contract, not a claim that `dak-svc-api` implements it today.

## Verification and deferred native work

The Reaper suite covers profile arithmetic and malformed input, duplicate roles, topology trust, P-core fallback, consent, mandatory restoration, optional capability degradation, topology staleness, telemetry session/sequence validity, hysteresis and plan-only KAPI behavior. CI is configured to run it with both the Reaper reference engine and VM.

Native completion still requires a versioned KAPI ABI, authenticated caller/capability grants, topology-generation binding, native affinity/quota enforcement, device-specific VRAM/I/O/interrupt/input/network providers, durable snapshots, idempotent restoration and physical-device measurements. QEMU smoke evidence is deferred until a native KAPI provider and kernel endpoint exist; a policy-only run in QEMU would not verify scheduler execution. A new Python contract test and shell-program QEMU test are omitted because DAK's engineering agreement requires new executable policy/tests to use Reaper or Pytyliki.


## Hybrid CPU placement extension

The placement planner now emits the seven-field candidate tuple:

`[status, mode, critical_role_masks, background_cpu_ids, online_cpu_ids, generation, reason]`

- Critical render, physics, input and audio roles prefer the verified online performance-core set when the profile requests it.
- Background work prefers online efficiency and standard cores. This is a candidate CPU pool, not an exclusive reservation or a promise that those cores are lower-power on every processor.
- If either side of the partition is missing, the planner emits a degraded shared-pool fallback. A missing P-core set never aborts game launch.
- A read-only topology emits observe-only pools and cannot authorize native affinity.
- The topology generation is carried through the KAPI plan. A stale generation is denied.
- Explicit consent, a before-state snapshot, mandatory apply/restore capabilities and native caller authentication remain required.

The DAK-owned C11 provider primitive is `native/gaming/`. Its CPU masks are caller-sized arrays of 64-bit words, sized from the highest sparse logical CPU ID in the validated topology. The new interface does not impose the legacy processor-control 64-bit affinity mask on a whole topology. The input record count remains bounded by the existing 1,024-record topology contract.

The C helper is not a scheduler, kernel syscall, driver or hardware controller. It validates provider data, prepares candidate masks and calculates frames-per-joule from valid energy windows. Pytyliki/KAPI must still authenticate and enforce any affinity request, and the kernel must return the applied state.

See [Duck gaming efficiency qualification](DUCK_GAMING_EFFICIENCY_V1.md) for the fourfold target and benchmark rules.


The v1 topology schema bounds logical CPU and core identifiers to the inclusive range 0–65,535 while allowing up to 1,024 records. The native C11 placement helper mirrors this exact contract. Its dynamically sized mask therefore supports up to 1,024 64-bit words (65,536 possible logical IDs) for this schema version; it removes the old 64-CPU limit without inventing a larger unsupported wire range. A future wider hardware-ID range requires a versioned schema and adapter change.


## Kernel scheduler capacity extension

The kernel processor scheduler now supports up to 1,024 topology slots, matching the current v1 topology record bound. Per-thread affinity is represented as sixteen 64-bit words rather than one 64-bit scalar. Raw hardware logical IDs may be sparse in the range 0–65,535; initialization maps them to dense scheduler slots, and the immutable sorted lookup map resolves raw IDs by binary search. This prevents a high raw ID from being used directly as an array index and avoids linear topology scans in the dispatch path.

Thread affinity is built with `duckos_scheduler_affinity_add_cpu()`, which maps a validated raw logical ID to a scheduler slot. Registration rejects empty masks and bits outside the configured slot count. CPU start/drain, dispatch, selection and offline checks now use the same mapping. The kernel scheduler CTest target is wired into the root CMake graph and the gaming efficiency CI workflow.

These are host-testable scheduler foundations, not proof of real SMP boot or native affinity changes from a game profile. The Reaper-to-KAPI path remains plan-only until a verified provider and authenticated kernel request path exist.

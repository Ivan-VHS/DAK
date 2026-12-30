# Potreby Reaper production-readiness audit v1

**Scope:** align the existing C17 combat authority with Reaper policy, the native input contract and the replay test harness. This document separates implemented behavior from host-dependent release work.

## Contract changes in this increment

- Combat ABI minor is **1.2**. The fighter input ring is fixed at eight entries; buffered moves expire after eight authoritative simulation frames.
- The combat runtime still advances one authoritative frame per 60 Hz step. A 60 Hz period is exactly (1/60) second; do not encode it as an exact integer duration of 16,666 microseconds.
- Frame-data requires startup > 0 and active > 0. Recovery may be zero; a zero-recovery move returns directly to Idle after its final active frame.
- Reaper policy accepts the current 15-fighter roster and validates the same 60 Hz / eight-entry / eight-frame input profile.
- `input_buffer.neka.rpr` is the generated Reaper composite built from `input_buffer_count_gate.ne.rpr`, `input_buffer_admit.ne.rpr` and the ordered link in `input_buffer_links.ka.rpr`. The entry function fails closed for malformed counts and reports whether an input can be queued.

## Audit traceability

| Audit area | Current evidence | Remaining boundary |
|---|---|---|
| A1 — fixed 60 Hz | `potreby_match_step()` is one authoritative frame. The Qt host feeds elapsed nanoseconds to `potreby_hyr_engine_advance_clock()`, which accumulates `elapsed_ns * 60` against a `1,000,000,000` threshold and caps catch-up to 16 steps. The 16 ms Qt timer is only a wake-up; it is not the simulation delta. | Other hosts must use the same rational 1/60-second accumulator and retain bounded catch-up. |
| A2 — buffered input | Eight-slot ring, eight-frame expiry, monotonic input sequence; regression checks queue retention through hit-stop. | Controller polling and event timestamps are host responsibilities. |
| A3 — replay | Version 2 little-endian `.rpl`, CRC32, input events and per-step state digests; 20 seeded replay round trips added. | The corpus checks deterministic playback against recorded step digests; it is not a signed anti-cheat format or a set of externally certified golden hashes. |
| B1 — fighter FSM | Idle, Startup, Active, Recovery, Hitstun, Blockstun and KO are authoritative. | Walk and Jump are not separate combat states in this ABI. |
| B2 — frame-data | Native and Reaper validation require positive Startup/Active; Recovery accepts zero and is bounded. | Animation-budget validation needs final per-move clip lengths and approved frame data. |
| B3 — cancels | Recovery does not currently admit a move cancel. | `can_cancel_on_hit` and explicit cancel windows are not implemented; do not expose them as enabled. |
| C1 — boxes | Fighter definitions keep hurtbox and pushbox separate; move definitions own hitboxes. | Visual overlay/debug tooling remains a host feature. |
| C2 — hit-stop | Simulation frame and round timer freeze while host step count advances; queued input is not consumed during the freeze. | Camera micro-shake is presentation-only and is not claimed by the combat core. |
| C3 — double-hit | `has_hit` prevents a move from confirming more than one hit in its active phase. | A globally unique `move_instance_id` is not part of the current ABI. |
| D — optics | Nine stage records and the software renderer exist. | Helios depth-aware swirl-bokeh and Industar microcontrast/vignette are not integrated into a depth-aware host post-process. Reaper metadata alone cannot apply these pixels. |
| E — audio | Host audio playback is presentation-only and does not alter combat timing or replay digests. | Real-time zero-allocation mixing, limiter measurements and sound-device qualification remain host-side gates; no separate Potreby audio module is introduced here. |
| F1 — QA | 20 seeded replay scenarios are encoded, decoded and replayed with per-step digest checks; a 1,000-round headless scripted-bot soak rotates through the 15-fighter roster. | Matchup certification and long-duration target-hardware soak remain open. |
| F2 — performance | No claim is made from source inspection alone. | Measure p50/p95/p99 tick cost on target hardware; the <2 ms threshold is not yet certified. |
| F3 — sanitizers | Existing CMake supports ASan/UBSan builds. | CI evidence must show the sanitizer build and all tests passing with no diagnostics. |
| F4 — package | The existing `potreby-package` target creates the package and SHA-256 sidecar. | Clean release extraction, host asset completeness and update/rollback remain separate gates. |

## Release gate

Potreby is **not declared v1.0.0 Production-Ready** by this increment. The next production blockers are the approved fighter atlases and frame data, host renderer integration for the two lens profiles, camera feedback, controller/window lifecycle, target-hardware frame-time measurements, sanitizer evidence, and a clean package install/rollback test.

Use the root README build commands and the Potreby CI workflow as the executable verification entry points. Any claim of completion must include the exact workflow run and target profile.

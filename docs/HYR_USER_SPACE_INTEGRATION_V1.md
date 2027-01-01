# HYR / HopeYouRise host integration v1

## Scope

This change adds a C11 host-adapter library to Duck. It is a user-space integration boundary for the standalone HYR engine; it is not a kernel subsystem, game launcher, compositor implementation or proof of a running native game session.

HYR simulation and Reaper game policy remain unprivileged libraries. Duck owns the host clock, input provider, session rights, output surface and presentation callback.

## Frame transaction

1. The caller supplies a monotonic timestamp. Clock regression or a pause larger than 250 ms faults the session instead of simulating an unbounded catch-up.
2. The adapter asks the host capability provider for INPUT | SIMULATE.
3. It reads at most 128 input events, checks strict sequence continuity, nondecreasing target-tick order, device generations, event kinds and tick bounds, then submits the complete batch atomically.
4. It calls the engine bridge with a bounded fixed-step budget of 1–64 ticks. The returned tick must match the previous tick plus the committed step count.
5. It rechecks RENDER | PRESENT, acquires one ARGB8888 surface, validates dimensions, pitch and buffer byte length, renders, presents and always releases the acquired surface.
6. Any malformed input, provider/engine failure, discontinuity or invalid surface faults the session. The caller must create a new session generation after recovery; old input sequences are not silently reused.

## Host ABI

The public header is include/dak/hyr/host.h; implementation is native/services/hyr_host/hyr_host.c.

The callback table is copied into the session at initialization. Its context remains host-owned and must outlive the session. Every callback returns zero on success. authorize() returns a positive value for denial and a negative value for provider failure.

submit_input_batch() must be all-or-nothing. read_input_batch() must return events in ascending sequence order after the supplied cursor. Input sequence gaps are rejected; device handles are generation-qualified. Input payloads are values only: no user pointers or executable callbacks are accepted.

The advance() callback is the narrow bridge to HYR/Reaper. It must apply input to the designated simulation ticks and report only committed ticks. render() is expected to use HYR's engine renderer or a verified renderer adapter. The host owns surface acquisition and presentation.

## Security boundary

- A capability check is required before input/simulation and again before render/present.
- Session ID, session generation and authority epoch are passed to the host capability provider on each check.
- The host adapter does not issue capabilities, create privileged handles, map MMIO, load drivers or change process priority.
- No imported game code is executed by the kernel.
- An authorized callback is only as strong as the connected host provider. Until it is wired to Duck's process-owned capability broker, this library is a tested adapter boundary, not kernel enforcement.

## Build and test

From the DAK repository root, configure CMake with BUILD_TESTING=ON, build targets dak_hyr_host and dak_hyr_host_tests, then run CTest filtered to dak-hyr-host-adapter.

## Maturity

Implemented: bounded host-adapter state machine, versioned callback table, input ordering/validation, capability callback gates, monotonic frame limits, surface bounds checks, fail-closed session state and host-independent C11 conformance tests.

Still required: actual Duck process/session provider, controller/input source, capability-ledger call sites, native window/surface provider, compositor present path, package/launcher integration and a Reaper/HYR build pinned into Duck's workbench graph. The current change does not claim those systems are complete.


## Canonical engine source versus current integration snapshot

The standalone reusable engine's canonical source is `Ivan-VHS/HopeYouRise/engine/hyr`. The Reaper `hyr/` tree is an existing integration snapshot used by current contracts and must not be silently assumed byte-for-byte or ABI-identical to the canonical source. Keep the active source pin explicit until the public animation/render surface and CMake integration are reconciled.

A future host-adapter refresh must pin one HopeYouRise commit and attach CMake/CTest plus Zig 0.17.1 build/test evidence from that exact SHA. The minimal consumer smoke test proves only the public runtime API path; Duck still owns the clock, input, session capabilities, surfaces and presentation. DAK does not gain authority over game-domain rules when integrating the canonical engine.

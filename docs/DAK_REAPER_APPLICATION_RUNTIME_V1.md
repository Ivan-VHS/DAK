# DAK Reaper Application Runtime v1

**Status:** implemented Reaper admission contract; native process execution remains provider-gated.  
**Owner:** DAK.  
**Language:** Reaper.

## Purpose

This module provides one policy entry point for first-party applications and future compatibility runtimes. It joins the existing DAK desktop sandbox, platform architecture catalogue and process-broker boundary instead of duplicating those contracts.

The application manifest reuses the nine-field descriptor from `DAK/security/desktop_sandbox.rpr`:

`[app_id, version, signer_id, sandbox_id, install_state, memory_limit_bytes, cpu_quota_percent, network_mode, requested_capabilities]`

A runtime binding is:

`[runtime_id, runtime_kind, architecture, entrypoint_id, runtime_available, process_provider_ready]`

Supported binding kinds are `dak-native`, `web-isolated`, `windows-pe`, `linux-elf` and `wasm-sandbox`. These are routing identifiers, not claims that every runtime is shipped. The architecture wildcard `any` is accepted only for `wasm-sandbox`; other targets use the DAK architecture catalogue.

## Admission sequence

The `launch_decision` function checks, in order:

1. Manifest and runtime-binding shape.
2. A known host architecture and exact target compatibility.
3. Independent catalog and publisher-signature verification inputs.
4. Installed package state and sandbox readiness.
5. Capability-subset and brokered-network policy through the existing desktop sandbox.
6. Runtime and process-provider readiness.
7. Explicit user approval.

Only the result `ready-for-launch-broker` may be passed to `launch_handoff_decision`. That function returns a broker-dispatch decision only when the trusted native process broker reports ready. The native broker must repeat the security checks before any side effect.

## Lifecycle and resource policy

Application state is monotonic and explicit:

`registered → verified → ready → starting → running ↔ suspended → stopping → stopped`

Failures may be recorded from the pre-running and active states. A stopped or failed application cannot silently return to running. User applications can request process stop only for their own non-system processes and with the process-control capability.

Memory reservations are measured in bytes and bounded to a 1 TiB policy ceiling. CPU reservations use percentages bounded to 100. Requests that exceed current available budgets are deferred rather than silently overcommitted.

## Verification

Run from the DAK repository root with the pinned Reaper checkout initialized:

```sh
export PYTHONPATH="$PWD/projects/reaper"
python -m reaper --check DAK/system/app_runtime.rpr
python -m reaper tests/reaper/app_runtime_tests.rpr
python -m reaper --engine vm tests/reaper/app_runtime_tests.rpr
```

The dedicated workflow executes the static check and both reference-runtime lanes.

## Explicit implementation boundary

This change adds executable Reaper policy and conformance tests. It does **not** create a process, load an executable, verify a cryptographic signature itself, install a package, enforce a kernel capability, provide a compositor, or implement NT/Win32, Wine/Proton or Linux compatibility. In particular, a Windows PE file may be inspected by existing DAK tools, but the `windows-pe` runtime remains blocked until a real and separately qualified NT/Win32 process and API provider is connected.

The purpose of this contract is to give those providers one strict admission interface without pretending they already exist.

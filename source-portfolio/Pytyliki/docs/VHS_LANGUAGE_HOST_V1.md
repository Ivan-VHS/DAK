# VHS Language Host v1 — Pytyliki target

**Canonical specification owner:** Reaper  
**Native host owner:** Pytyliki  
**Contract:** `vhs.language-host.v1`  
**Status:** C11 host foundation implemented; platform build and sandbox qualification pending  
**Machine-readable contract:** [`vhs.language-host.v1`](https://github.com/Ivan-VHS/Reaper/blob/main/language-fabric/v1/host-contract.v1.json)  
**Canonical schemas:** [host contract](https://github.com/Ivan-VHS/Reaper/blob/main/language-fabric/v1/host-contract.schema.json) · [VHS-IR](https://github.com/Ivan-VHS/Reaper/blob/main/language-fabric/v1/ir.schema.json) · [Module Call](https://github.com/Ivan-VHS/Reaper/blob/main/language-fabric/v1/module-call.schema.json)

## Responsibility

The Pytyliki host is the only component allowed to cross from a Reaper-owned execution plan into native process, memory, runtime, ABI or operating-system mechanisms. It does not own source-language grammar or reinterpret Reaper semantics.

The host consumes a validated plan and returns a structured result. It must not accept raw shell command strings, infer capabilities from a language name or execute a language pack during import.

## Required services

| Service | Contract |
|---|---|
| `workspace.inspect` | Enumerate selected workspace files with canonical paths, byte limits and no execution |
| `language_pack.validate` | Validate descriptor shape, version, provenance and content hash |
| `adapter.resolve` | Resolve a trusted adapter by stable ID, version, digest and supported feature set |
| `toolchain.discover` | Locate an already installed compiler/runtime and report exact version and identity |
| `ir.verify` | Verify VHS-IR types, CFG, effects, ownership, ABI and resource bounds |
| `execution.plan` | Produce an inert launch plan; do not spawn processes |
| `execution.launch` | Launch one approved backend with structured argv, environment allowlist and sandbox policy |
| `execution.cancel` | Cancel only a process created by the current host session |
| `execution.evidence` | Return exit status, timing, resource accounting, stdout/stderr references and source/adapter hashes |

## Request boundary

Every request carries `contract_id`, `abi_version`, `request_id`, `operation`, typed payload, explicit capabilities and a resource budget. Unknown contract versions, operations, effects, flags and fields fail closed.

Pointer-bearing calls require structure size, ABI version, explicit ownership and lifetime. A callee never retains caller-owned pointers unless the contract says so. Errors use stable status codes and preserve source spans.

## Execution requirements

- inspect, parse, verify and plan are read-only.
- execute is unavailable until the runtime adapter and sandbox are verified.
- network is denied by default; filesystem is confined to the selected workspace.
- process creation requires a dedicated capability and a structured argument vector.
- no shell interpolation, implicit PATH trust, ambient environment inheritance or working-directory guess.
- no driver, firmware, device, kernel, audio-device or privileged operation is part of ordinary language execution.
- memory, step, process-count and wall-time budgets are mandatory and enforced by the host, not advisory metadata.
- process exit, timeout, cancellation and crash remain distinguishable in evidence.

## Initial vertical slice

The initial native verifier is available through `pl_vlf_ir_verify` and uses the bounded C11 VHS-IR v1 profile; it rejects unsupported constructs rather than interpreting them.

The first production slice should be **Reaper source → Reaper typed IR → verifier → one local execution backend**. Add one foreign language only after the host can enforce isolation and capture reproducible evidence. A foreign adapter must not be advertised as verified merely because its compiler is installed.

Pytyliki currently supplies bounded native systems capabilities but does not yet provide a production-qualified language-host supervisor. This document is an implementation contract, not a claim that every registered language is executable.

## Current C11 implementation slice

The `src/vhs_language_host.h` / `src/vhs_language_host.c` implementation provides ABI-v1 fixed-capacity language, toolchain and adapter records; duplicate and bounds checks; candidate/PATH discovery; SHA-256 executable fingerprints; adapter trust/conformance admission; capability and budget admission; and platform-specific process launch.

- POSIX execution requires Bubblewrap, unshared namespaces, network denial, workspace-only writable access, read-only system runtime roots, RLIMITs and a wall-time timeout.
- Windows execution uses an AppContainer without network capabilities, a restricted environment, a Job Object and a temporary workspace ACL that is restored during cleanup.
- Missing sandbox prerequisites deny launch. There is no unsandboxed fallback.
- The trusted host supplies the signature-verification callback. The host code does not ship its own Ed25519 keyring.
- The registry is currently in-memory. Atomic `.vlfp` manifest/signature persistence is present, but registry loading/recovery after restart, compiler version probes, output capture, durable evidence, process cancellation handles and instruction-level step metering remain pending.
- Runtime extra-path mounts are disabled in v1. This avoids exposing arbitrary host files through caller-supplied read-only mounts.

The native GUI target `vhs-foundry` is an initial read-only Windows shell. It lists language identities, discovers/fingerprints candidate toolchains and opens source files for bounded inspection/preview (1 MiB maximum, no execution). It does not yet import complete workspace trees, install adapters, launch jobs or display durable execution evidence.

These limits are intentional and are not production sandbox qualification. See [Foundry implementation status](https://github.com/Ivan-VHS/Reaper/blob/main/docs/VHS_FOUNDRY_IMPLEMENTATION_STATUS_V1.md) for the integrated status and acceptance gates.

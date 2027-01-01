# Reaper Provider SDK v1

This directory is the provider-side SDK snapshot for Reaper's versioned cross-repository ABI.

## Files

- `include/reaper/typed_registry.h`: canonical typed value and operation declarations.
- `include/reaper/provider_sdk_v1.h`: native provider registration ABI.
- `include/reaper/provider_runtime_contract_v1.h`: lifecycle and ownership contract.
- `contracts/system_contracts.v1.json`: machine-readable system contract.

## Native provider

A native provider exports exactly:

```c
int32_t reaper_provider_register_v1(const ReaperProviderHostV1 *host);
```

The provider calls `host->register_export(host->context, &export_descriptor)` for every canonical operation it owns. Reaper's host fans that export out only to consumer repositories in the verified manifest, pins the artifact, validates provenance and ABI, and seals the shared registries before any import is callable.

The provider must not copy another repository's algorithms. Its handlers must delegate to its own canonical implementation.

## Safety and lifecycle

Native modules execute in-process; SHA-256 pins integrity but do not sandbox code or establish publisher identity. The host supplies an explicit absolute path and artifact digest. Do not close the module while a registered handler can still be reached. Calls are synchronous and typed.

A provider is not bindable until the external manifest records `verified` maturity. Source files or an open PR are not build evidence.

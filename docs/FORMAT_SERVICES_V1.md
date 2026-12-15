# DAK Format Services v1

DAK integrates the Reaper Format Fabric through a DAK-owned user-space service broker. The Reaper library supplies bounded format mechanics; DAK supplies application/service policy and the capability set received from its trusted host.

## Services

- JSON validation for application manifests, configuration and state snapshots.
- Safe HTML-fragment sanitization for help panels and application surfaces.
- Read-only parameterized SQL plan creation for a separately qualified storage provider.
- Malbolge source inspection and explicitly granted, budgeted VM execution.

The broker is C11 and links the pinned Reaper C17 target through the ecosystem/Reaper submodule. It does not duplicate or fork the Reaper compiler.

## Capability boundary

The host provides a broker with a versioned capability mask and strict byte, token, nesting, output and instruction-step limits. The default policy can omit Malbolge execution while still allowing source inspection. SQL planning is not database execution; DAK must attach a storage adapter with its own schema, transaction, authorization and query-budget checks.

This library is not a kernel syscall, process sandbox or privilege boundary. The current DAK kernel does not yet enforce a complete user process/capability model. Until that exists, only a trusted DAK host service may construct and distribute broker instances; an application must not be allowed to set its own capability mask.

## Ownership

Reaper owns format grammar, language semantics and native format ABI. DAK owns user-facing applications, broker integration, storage providers, policy and future native isolation. The kernel remains outside this first service slice.

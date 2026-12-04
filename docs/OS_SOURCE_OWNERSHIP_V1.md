# DAK OS source ownership v1

**Owner:** Ivan-VHS/DAK  
**Status:** repository ownership rule  
**Applies to:** all DAK operating-system source, specifications, policy, tests, documentation, integrations and release work.

## Decision

DAK is the sole project and repository owner of the DAK operating system. All development whose product purpose is to implement, change, test, integrate, document or ship DAK as an operating system belongs in the DAK repository.

This applies regardless of programming language, source extension, implementation layer or execution backend. DAK-owned Reaper files (`.rpr`) are operating-system source files written in the Reaper language; they belong in DAK and remain DAK-owned.

## Repository responsibilities

| Repository / project | Owns | Does not own |
|---|---|---|
| **DAK** | OS architecture and requirements; boot; kernel; memory/process/IPC/syscalls; drivers/devices; VFS/storage/network; system services; security; desktop/mobile shells; MORA OS integration; install/update/recovery; OS policy source and tests; images and release evidence | General-purpose Reaper language implementation and unrelated specialist tools |
| **Reaper** | Reaper language specification, grammar, compiler, type/effect/ownership analysis, IR, interpreter/VM, standard library, native toolchain, IDE/Studio, LSP/DAP and general language tooling | DAK kernel, DAK OS source, DAK-specific system services, desktop/mobile shell implementation, drivers, OS manifests or DAK release logic |
| **Pytyliki** | Bounded native processor, hardware and target-specific mechanisms exposed through versioned interfaces | DAK OS product architecture, desktop/mobile product behavior or system-policy ownership |
| **Other federated projects** | Their declared specialist domains and versioned interfaces | DAK OS source or unreviewed privileged authority |


## Non-destructive Reaper heritage migration

When moving OS heritage from Reaper into DAK, **copy and adapt before considering any upstream deprecation**. Keep the Reaper originals intact while DAK integrates and verifies its copy. Record upstream revision/blob provenance, DAK destination, build/test status and remaining parity gates. Do not submit source-deletion changes to Reaper as part of the DAK migration tranche. Any later deprecation is a separate human-reviewed change and requires complete behavioral parity, downstream migration and rollback evidence.
## Reaper language use inside DAK

DAK may use Reaper source for portable system policy, validation, service orchestration and conformance tests. Those files are committed under DAK's owned directories, for example:

- `policy/specs/**` — versioned OS policy contracts;
- `policy/tests/**` — Reaper-language OS conformance fixtures;
- `dak/**` — DAK application/system components where their existing ownership is defined.

The Reaper repository remains an upstream language/toolchain dependency. DAK's pinned Reaper checkout is used to parse, test, type-check or execute DAK-owned source. A successful Reaper test does not move ownership of that source into the Reaper repository and does not prove privileged native enforcement.

## Change-routing rules

1. A change to DAK behavior, OS requirements, native mechanisms, system policy, boot, drivers, UI shells, installation, recovery or release belongs in DAK.
2. A general language/compiler/runtime/tooling correction that benefits Reaper programs independently of DAK belongs in Reaper. DAK consumes it through an explicit pinned dependency update.
3. If a DAK feature needs a missing Reaper language capability, keep the DAK requirement, source fixture and acceptance test in DAK; implement the general language/toolchain capability in Reaper only when it is a reusable language concern.
4. If a DAK feature needs a native hardware mechanism, keep the OS contract and integration in DAK; implement the bounded native mechanism in Pytyliki under its own contract and provenance.
5. Do not move DAK-specific `.rpr` modules, desktop/mobile sources or system-service implementations into the Reaper repository.
6. A DAK release or image must pin and verify each external toolchain dependency. The toolchain repository is not a source-of-truth location for DAK OS code.

## Review checklist

- Is the change DAK OS behavior or source? It belongs in DAK.
- Is a `.rpr` file a DAK OS policy, service, shell or conformance test? It belongs in DAK.
- Is the change a reusable Reaper language/compiler/runtime fix? It belongs in Reaper.
- Does the change touch hardware/processor mechanisms? Use the DAK-owned integration contract and the Pytyliki boundary.
- Are source ownership, pinned versions, tests and maturity claims consistent?

No repository split, language choice or submodule location changes the ownership rule.

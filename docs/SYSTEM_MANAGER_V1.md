# DuckOS Reaper System Manager v1

## Purpose

`kernel/system_manager.rpr` is the unified Reaper control-plane policy for process lifecycle, process inspection, thread/scheduler admission, CPU offlining, service supervision, kernel operation authorization and application launch requests.

It composes the existing processor policy, ELF64 validator, userspace execution validator, VFS path policy and DABI64 request validator. It does not replace those subsystems or claim that a successful policy decision has already changed hardware state.

## Process model

A process record is a fixed 15-field tuple:

```text
[pid, generation, parent_pid, parent_generation, name, priority, state,
 memory_bytes, memory_limit_bytes, cpu_percent, capabilities, thread_ids,
 protected, created_tick, exit_code]
```

The registry enforces unique live PIDs, exactly one protected init process, parent identity by PID plus generation, capability attenuation, bounded memory/CPU metadata and valid state transitions. A separate PID-generation history must be retained across process reaping; a reused PID is accepted only with a strictly larger generation. This prevents stale handles and delayed signals from accidentally targeting a later process that inherited the same numeric PID.

Lifecycle transitions are explicit: `created → ready → running`; a running process may become blocked, sleeping or stopping; a stopping process may become stopped, exited or failed. Terminal processes cannot silently return to running. Reaping is restricted to the owning parent, requires `process.wait`, and refuses to remove a process while it still has live descendants.

The manager exposes capability-gated inspection, stop, continue, graceful terminate and force-kill decisions. PID 1 and every record marked protected are never signal targets. Force-kill additionally requires `process.kill`.

## Application launch path

The manifest tuple is:

```text
[app_id, generation, name, version, executable_path, sha256_digest,
 architecture, abi_version, required_capabilities, entry_point,
 stack_bytes, argv_bytes, enabled]
```

Admission requires an enabled x86_64 / DABI64 v1 application, a safe absolute path under `/apps` or `/system/apps`, an ELF executable, a SHA-256 digest, capabilities contained within the launcher grant, and trusted verifier evidence bound to the exact application ID, generation and digest. The ELF validator restricts this launch path to the supported static ELF64 ET_EXEC subset. The user execution descriptor must match the manifest entry point, stack and argv bounds and include `process.exec`.

A successful launch decision produces a DABI64 v1 process-spawn request envelope. The native verifier must create the signature attestation; Reaper only checks that the attestation matches the manifest. The DABI64 kernel adapter must validate the request again using kernel-owned caller identity and capability state.

## Kernel, processor and service controls

The manager exposes a narrow allowlist: read-only kernel and processor inspection, CPU core drain at a quiescent point, signed kernel update staging with rollback readiness, and graceful shutdown requests at a safe point. Unknown operations are denied. CPU offlining composes the processor policy's draining, runnable-thread, interrupt, lock and DMA checks, plus preemption depth.

Service descriptors track criticality, dependency names, restart count, restart limit, next eligible start tick, backoff and health. Restart admission requires `service.restart`, satisfied dependencies, an available retry budget and an expired backoff. Restart staging increments the retry count and exponentially increases the next backoff.

Audit records use strictly increasing sequence numbers and a bounded journal. Gaps, replay and journal overflow are rejected; a durable audit sink remains a native responsibility.

## DABI64 operations

| Operation | ID | Purpose |
|---|---:|---|
| Process spawn | 4097 (0x1001) | Start a validated application/process |
| Process wait | 4098 (0x1002) | Wait for a child and collect its exit status |
| Process signal | 4099 (0x1003) | Stop, continue or terminate a process |
| Process exit | 4100 (0x1004) | Report process termination |

The request envelope is the existing DABI64 v1 eight-field header:

`[struct_size, version, operation, flags, payload_size, request_id, handle, sequence]`

The manager authorizes the operation with the DABI64 contract and returns a typed payload plus an explicit adapter-required status. It does not execute an arbitrary command string or call a host shell.

## Use and verification

From the DAK repository root, with the pinned Reaper runtime available at `ecosystem/Reaper`:

```sh
PYTHONPATH=ecosystem/Reaper python -m reaper --check kernel/system_manager.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper examples/system-manager.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --engine vm examples/system-manager.rpr
```

The `DAK Reaper OS heritage` workflow runs these checks with both the reference engine and VM engine. The fixture tests process generation/reuse, process tree ownership, lifecycle, capability attenuation, protected-process rules, DABI64 admission, static ELF launch admission, thread scheduling, CPU offlining, kernel operation gates, service restart backoff and audit ordering.

## Implementation boundary — read before treating this as a live process manager

The Reaper manager is a policy and request-composition layer. It is not yet a fully wired privileged process manager for a booted machine.

In the current source tree, `kernel/src/syscall.c` dispatches the early write/read/open/close/yield calls; it does not yet dispatch the DABI64 process spawn/wait/signal operations. `kernel/src/process.c` contains an early cooperative process runner, not a complete per-process address-space and user-mode runtime. The ELF64 and user-execution Reaper modules validate descriptors; they do not read an executable, allocate/map all user pages, install a process context or transfer to Ring 3. The native DABI64 process code validates a trap/return frame and user address ranges; it is not itself the complete process loader or operation dispatcher.

Therefore, a successful result such as `dispatch-native-adapter-required` means **the request passed policy and is ready for a trusted native adapter**. It does not mean the process has already started. Production activation still requires the native DABI64 operation dispatcher, generation-backed process/handle tables, per-process address spaces, ELF file loading and page mapping, user-mode context creation/return, scheduler integration, signal delivery, wait/reap integration, trusted signature verification and durable audit wiring. Each native adapter must derive caller identity and grants from kernel state rather than accepting them from an application-supplied Reaper record.

This boundary is deliberate: the manager is useful and testable now, without pretending that policy validation alone is privileged kernel functionality.

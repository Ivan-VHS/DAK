# DAK security runtime — Reaper-first implementation

Reaper is the policy language and source of truth for this security workstream.
The executable policy and conformance tests are:

- src/DAK/security/security_runtime.rpr
- tests/reaper/security_runtime_hardening.rpr

The Reaper language does not acquire ambient filesystem, process or namespace
authority. It validates requests and produces typed, bounded host-operation
plans. A trusted native provider must authenticate the caller, re-check every
capability, validate operation payloads and enforce the OS boundary.

## Reaper policy and intrinsics

The Reaper policy covers these operation families:

| Reaper API | Decision made in Reaper | Native intrinsic / host operation |
|---|---|---|
| safe_log_record, redact_field, redact_text | Redact credential fields and discard messages containing recognised secret markers | Local Reaper policy; no OS privilege |
| process_environment_report, process_dump_record | Return names only and suppress raw dump payloads | process.environment_names |
| sandbox_launch_request | Require a fixed executable/argv, private workspace, namespaces, seccomp, no-new-privileges, network denial and resource limits | process.spawn_isolated |
| inotify_watch_request | Admit a trusted local watch configuration | io.watch_directory |
| inotify_event_request | Admit close-write/moved-to events for owned stable regular non-symlink inputs; enforce limits | io.inotify_exec |
| atomic_write_plan | Validate target, parent, no-follow path, ownership, content bound and operator approval | io.atomic_replace |

The C17 Reaper intrinsic catalogue and ReaperSystemHost registry now include
56 intrinsic entries and additive, separately capability-gated operations:

| Reaper intrinsic | Native operation | Required grants |
|---|---|---|
| process.spawn_isolated | REAPER_SYSTEM_PROCESS_SPAWN_ISOLATED | PROCESS_CONTROL + PROCESS_ISOLATE |
| io.watch_directory | REAPER_SYSTEM_FS_WATCH_DIRECTORY | FS_HANDLE + FS_WATCH |
| io.inotify_exec | REAPER_SYSTEM_FS_INOTIFY_EXEC | FS_HANDLE + FS_WATCH + PROCESS_CONTROL + PROCESS_ISOLATE |
| process.environment_names | REAPER_SYSTEM_PROCESS_ENVIRONMENT_NAMES | PROCESS_INSPECT |
| io.atomic_replace | REAPER_SYSTEM_FS_ATOMIC_REPLACE | FS_WRITE + MEMORY_ACCESS |

The intrinsic resolver checks arity, target, effects and the intrinsic capability
mask. The reaper_intrinsic_invoke_host bridge then checks the host ABI and its
independent capability mask before dispatch. PROCESS_CONTROL does not imply
PROCESS_ISOLATE; FS_HANDLE does not imply FS_WATCH.

The same operation names and grants are registered in DAK's DakSystemHost
catalogue so the Reaper and DAK host ABI contracts stay aligned.

## Security guarantees and limits

### Secret-safe diagnostics

Reaper classifies common credential-bearing field names and conservatively
redacts a whole text record when common token, password, bearer or private-key
markers are present. This is defence in depth, not proof that arbitrary text
is secret-free.

The process environment API accepts names only; it has no parameter for
environment values. The native provider must obey the kernel's process
inspection permissions, validate ASCII environment names, and return only
names. permission-denied, process-not-found and proc-unavailable remain
distinct outcomes. Raw process memory is never exported to ordinary logs.

### Sandboxed execution

The Reaper policy rejects shell interpreters, non-allowlisted executable paths,
unbounded argv, non-private workspaces, missing capabilities and unavailable
namespace providers. It produces a process.spawn_isolated request only when
the policy is satisfied.

The native ReaperSystemHost operation and its capability tests are present,
but a production Linux namespace/seccomp launcher is not yet attached to the
host dispatch table. Until that provider is implemented and qualified, calls
must return adapter-unavailable. There is no fallback to ordinary process
execution, and this branch does not claim that every DAK application is already
sandboxed.

### Trusted-directory inotify

Reaper requires a private, trusted watch configuration, fixed executable and
argv, suffix allowlist, one explicit input placeholder, and limits for file
size, CPU, memory, wall time, process count and event rate. Only close-write
and moved-to events for owned, stable regular non-symlink files are admitted.

The native host operation and independent capability gates are registered.
A production provider still needs to implement directory handle ownership,
inotify queue-overflow recovery, O_NOFOLLOW staging, stable inode verification,
rate limiting, and sandboxed hand-off. Until that provider is attached, the
operation fails closed.

### Atomic file replacement

Reaper's atomic_write_plan validates the explicit target and requires a
safe parent walk, owned regular-file replacement, bounded content and explicit
operator approval. It requests private mode plus file and parent-directory
durability.

The narrow desktop syscall adapter remains in
src/desktop-native/src/atomic_file_write.hpp. POSIX uses no-follow directory
traversal, exclusive same-directory temporary creation, file fsync, renameat
and parent-directory fsync. Windows uses CREATE_NEW, FlushFileBuffers and
write-through replacement. This is native syscall glue behind Reaper policy,
not a second policy implementation.

## Implementation boundary

This is a Reaper-first policy and ABI migration, not a claim that native
providers already exist. The source-level policy, intrinsic catalogue,
resolver, host bridge and regression contracts are implemented. The compiler
front end still needs to lower the high-level .rpr security request forms
into the registered typed intrinsic calls. Platform providers still need to
perform Linux isolation, inotify monitoring and process-environment inspection.
Those operations must remain fail-closed until their providers pass integration
and booted-kernel tests.

The C and C++ code retained in this workstream is limited to trusted system
dispatch and OS-specific filesystem syscalls that Reaper cannot execute as
pure language code. No Python security implementation remains in this
workstream; Python is used only by the Reaper reference runtime/toolchain.

## Validation

The .github/workflows/reaper-security-runtime.yml workflow runs:

1. Reaper syntax/type checks and the same .rpr policy suite on the reference
   interpreter and the VM engine.
2. Native DAK SystemHost catalogue and capability-gate tests.
3. Native atomic-write durability and symlink-rejection tests.
4. Reaper C17 intrinsic resolver and dual-boundary host-dispatch tests,
   including the system ABI catalogue regression.

The checks use fake host dispatchers for operation-gate tests. They do not
prove that a real Linux namespace launcher, inotify provider, firmware Secure
Boot verifier, package-signature trust store or TPM measured-boot provider is
already installed.

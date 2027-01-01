# DAK security runtime — Reaper-first implementation

Security policy, admission decisions, redaction rules and workflow orchestration
for this security workstream are implemented in Reaper:

- src/DAK/security/security_runtime.rpr
- tests/reaper/security_runtime_hardening.rpr

The Reaper module is the source of truth for policy. It does not gain ambient
filesystem, process or namespace authority. Privileged effects are represented
as bounded requests and must pass the native DAK system ABI before a trusted
platform provider can perform them.

## Reaper policy modules

### Secret-safe diagnostics

secret_field_name classifies common credential-bearing field names.
redact_field replaces values for these fields. redact_text uses a deliberately
conservative whole-record redaction strategy when it sees common credential
markers; it does not claim that heuristics can recognise every secret format.

process_environment_report accepts variable names only. It has no argument
for variable values and preserves permission-denied, process-not-found and
proc-unavailable states. The OS-side /proc or process-inspection provider must
obey the caller's kernel permissions and return names only.

process_dump_record emits suppression metadata only. Raw process memory never
belongs in ordinary logs.

### Sandboxed execution admission

sandbox_policy_valid enforces a private user, mount, PID and network namespace,
a read-only root, no_new_privileges, a seccomp profile, network denial and
explicit resource bounds.

sandbox_launch_request rejects shell interpreters, rejects non-allowlisted
executable paths, requires a fixed argv vector, verifies a private workspace,
and requires both a ready provider and a separately granted isolation
capability. It emits the native operation process.spawn_isolated.

### Trusted-directory inotify admission

inotify_config_valid requires an absolute private directory, trusted
configuration ownership, one fixed executable and argv, one explicit
{file} argument, safe suffixes and limits on file size, runtime, CPU, memory,
process count and event rate.

inotify_event_allowed admits only close-write/moved-to events for owned regular
non-symlink files with stable identity. inotify_event_request produces the
native fs.inotify_exec operation only after both configuration and event
admission succeed.

### Atomic replacement admission

atomic_write_plan validates the exact absolute target, content bound, parent
ownership, no-follow path walk, regular-file target and explicit replacement
approval. It emits the existing fs.atomic_replace native request with private
mode plus file and parent-directory durability requirements. It never guesses
the operator's intended target.

## Native host boundary

DakSystemHost in src/native/reaper/include/dak/reaper/system.h is the trusted
host boundary. Security-specific operations have separate capability bits and
registered operation IDs:

| Reaper request | Native operation | Required grants |
|---|---|---|
| process.spawn_isolated | DAK_SYSTEM_PROCESS_SPAWN_ISOLATED | PROCESS_CONTROL + PROCESS_ISOLATE |
| fs.watch_directory | DAK_SYSTEM_FS_WATCH_DIRECTORY | FS_HANDLE + FS_WATCH |
| fs.inotify_exec | DAK_SYSTEM_FS_INOTIFY_EXEC | FS_HANDLE + FS_WATCH + PROCESS_CONTROL + PROCESS_ISOLATE |
| fs.atomic_replace | DAK_SYSTEM_FS_ATOMIC_REPLACE | FS_WRITE |

The new DakSystemHost registry tests prove operation lookup, independent
capability enforcement, and fail-closed behavior when no trusted provider is
attached. The provider's operation-specific request parser must still validate
all paths, argv entries, file identities, limits and ownership before acting.

Important maturity boundary: this change ports the policy and test layer to
Reaper and registers the host operation gates. It does not manufacture a Linux
inotify provider or a namespace launcher for every target. Until a platform
provider is attached, the generic host API returns adapter-unavailable; it
must not fall back to an unrestricted process. Native provider integration and
booted-kernel enforcement remain separate qualification work.

The desktop atomic_file_write.hpp remains a narrow native filesystem
implementation behind the same policy decision. Its OS-specific openat,
O_NOFOLLOW, O_EXCL, fsync, renameat and Windows write-through calls are syscall
glue, not a second policy engine. Keep its regression tests because those
assertions exercise the native durability and symlink boundary that Reaper
cannot emulate from pure source.

## Reaper validation

The .github/workflows/reaper-security-runtime.yml workflow checks and executes
the same .rpr regression suite on both the pinned Reaper reference runtime and
the VM engine. It also compiles and runs the native DakSystemHost
capability-gate test with strict C warnings.

No Python implementation remains in this security workstream. Python may still
be used by the Reaper toolchain itself as its reference-runtime implementation;
the DAK security policy source, entry points and policy tests are Reaper.

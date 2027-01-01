# DAK security controls

This directory contains executable host-side security tools used by DAK development and service workflows. The Linux tools rely on the host kernel's namespaces and Bubblewrap; they are not evidence that the experimental DAK kernel already provides a complete application security boundary.

## Rootless command sandbox

The duck-sandbox.py runner executes a fixed executable plus argv, never a shell command string. It uses private user/PID/network/IPC/UTS namespaces, a private PID view and device directory, fresh temporary filesystems, a read-only system runtime, a private HOME, an empty child environment, PR_SET_NO_NEW_PRIVS, and CPU/address-space/file-size/process/file-descriptor limits. The workspace is read-only by default. Writes require the explicit --writable-workspace option.

Example:

    python3 native/security/duck-sandbox.py \
      --workspace /absolute/path/to/agent-work \
      --wall-seconds 180 --cpu-seconds 60 --memory-mib 2048 \
      --process-count 32 -- python3 -m compileall .

Requirements and behavior:

- Linux, an unprivileged user, and a working bwrap installation are required.
- Missing Bubblewrap, namespace setup failure, a non-private workspace, or root execution causes a refusal. There is no unsandboxed fallback.
- Network access is isolated by the private network namespace.
- The tool does not claim a custom seccomp profile, LSM policy, device broker, GPU delegation or a high-assurance hostile-code boundary. Keep valuable secrets outside the workspace.

## Trusted-directory inotify-exec

The inotify-exec.py utility accepts a private JSON configuration. The executable and argv are fixed by that file; the filename is never interpreted as a command. Files are opened without following symlinks, checked as regular files owned by the invoking user, copied into a private temporary job directory, and mounted read-only as /workspace/input plus their configured suffix for the sandboxed process.

Example configuration:

    {
      "version": 1,
      "watch_directory": "/home/user/inbox",
      "match_suffixes": [".task"],
      "command": ["/usr/bin/example-processor", "--input", "{file}"],
      "max_file_bytes": 67108864,
      "wall_seconds": 120,
      "cpu_seconds": 60,
      "memory_mib": 1024,
      "process_count": 16,
      "max_runs_per_minute": 10
    }

The configuration file must be an absolute path to a regular file owned by the current user and not group/world-writable. The watched directory must be absolute, user-owned, and not group/world-writable. The executable must resolve inside /usr/bin, /bin, /usr/sbin or /sbin; shell interpreters are rejected. Only close-write and moved-to events are accepted. File size, wall-time, CPU, memory, process count and run rate are bounded.

    python3 native/security/inotify-exec.py --config /absolute/path/to/watch.json

The command runs as the invoking host user inside Bubblewrap namespaces. Do not expose a writable host home or mount secrets into the job.

## Secret-safe diagnostics

The dak-secure-log.py utility has three modes:

- redact-stdin masks common credential formats before text is emitted. It remains pattern-based defence in depth and cannot prove arbitrary log text is free of secrets.
- process-environ reports variable names but never values. It respects the host kernel's /proc access rules and reports permission-denied, process-not-found or proc-unavailable instead of bypassing them.
- process-dump emits suppression metadata only. Raw memory contents are not copied to ordinary logs.

Examples:

    python3 native/security/dak-secure-log.py redact-stdin < application.log
    python3 native/security/dak-secure-log.py process-environ --pid 1234
    python3 native/security/dak-secure-log.py process-dump --pid 1234

For diagnostic systems, use the process-environment mode rather than logging raw /proc/PID/environ. A separately privileged forensic workflow must use an isolated evidence store with access control and audit, not this public-log path.

## Atomic file replacement

The desktop-native atomic_file_write.hpp helper now provides a durable replacement primitive:

- POSIX opens each parent directory component with O_NOFOLLOW, rejects parent traversal, symlink and non-regular targets, creates a unique temporary file with O_EXCL, writes and fsyncs it, uses renameat, then fsyncs the parent directory.
- Windows creates the temporary with CREATE_NEW, flushes the file and uses write-through replacement.
- New POSIX files are mode 0600; existing regular files owned by the caller retain their permission bits. Replacing a file owned by another user is rejected.

The API still replaces the exact target path supplied by its caller. The calling application remains responsible for selecting the intended path and contents and obtaining user approval for destructive user-facing operations.

## DAK kernel and firmware maturity

The repository already contains a native capability ledger with scoped, generation-bound grants, quotas, delegation and revocation, plus Reaper policy contracts for sandbox admission, package manifests and Secure Boot evidence. These are useful building blocks, but they do not prove that every application is launched through them.

The following remain separate qualification gates and are not claimed as implemented by these host tools:

- A general DAK user-process model with per-process address spaces, page-fault isolation, authenticated syscall dispatch and a process-owned capability handle table. The current native boot image still uses an experimental Stage-1 execution path.
- An in-kernel privilege and object broker connected to every device, VFS, process, IPC and application entry point.
- A production package installation service that verifies Ed25519 publisher signatures against an enrolled/revocable trust store and commits a durable, rollback-safe transaction. A signature_valid field in a policy manifest is not cryptographic verification.
- UEFI Secure Boot qualification: signed PE/COFF loader and kernel artifacts, authenticated EFI key lifecycle, DBX enforcement, anti-rollback and firmware test evidence. Reaper's current Secure Boot module validates verifier evidence; it does not itself access EFI variables or verify image signatures.
- TPM-backed measured boot with actual quote verification and PCR policy enforcement.

The scope boundary is deliberate: host-side isolation and safer diagnostics are now executable, while native kernel and firmware claims remain gated on their own implementations and hardware/VM evidence.

# Duck Bounded VFS v1

**Target:** `dak_vfs_mem`  
**ABI:** `include/dak/storage/vfs.h`  
**Implementation:** `native/storage/vfs_mem.c`  
**Tests:** `native/storage/tests/test_vfs_mem.c`

## Executable behavior

The current memory-backed VFS implements:

- A fixed root namespace and bounded node/handle tables.
- Directory and file creation using caller-owned data buffers.
- Owner and mode-based read/write/search checks, plus a root service identity.
- Open handles scoped to the process that opened them.
- Bounded sequential reads/writes, seek, close and file metadata.
- Directory enumeration with required-capacity reporting.
- Rename, unlink, non-empty-directory checks and open-handle protection.
- Absolute path canonicalization through the shared path-normalization boundary; `..`, backslash, drive prefixes and control characters are rejected.

The implementation never allocates memory. Each created file is backed by a caller-provided buffer with an explicit capacity. Writes may be partial at the end of that buffer; the number of bytes written is returned to the caller.

## Security and execution boundaries

- The VFS trusts `caller_process` only as an integration parameter in this host-testable implementation. Production Duck must pass a process identity derived from the kernel's syscall frame, not from UI input.
- Process ID 1 is the reference root service identity. The production service broker must bind that identity to a kernel-owned capability and must not expose it as an ordinary application choice.
- Mode bits cover owner and other permissions; there is no group model, ACL database, mount namespace or credential database yet.
- File content persists only while the caller-owned memory remains alive. There is no block driver, journaling, crash consistency, filesystem image, fsck or reboot persistence.
- Symlink creation/resolution is deliberately absent. The path check rejects lexical traversal but cannot replace a future symlink-safe VFS resolver.
- Unlink is denied while a file handle is open. Directory removal is allowed only when the directory is empty.
- Rename refuses to replace an existing node and rejects moving a directory beneath itself.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build --target dak_vfs_mem_tests --parallel
ctest --test-dir build -R "^dak-bounded-vfs$" --output-on-failure
```

The focused test exercises permission denial, file ownership, directory enumeration, handle isolation, read/write/seek, stale handles, open-file deletion protection, rename and path traversal rejection.

## Remaining integration gates

Persistent Duck storage still needs a kernel-owned VFS/syscall provider, a selected on-disk filesystem, block-device discovery, DMA/IRQ-safe driver integration, write ordering, flush/barrier semantics, journaling or copy-on-write recovery, mount lifecycle, quotas, per-user ACLs and crash/power-loss qualification.

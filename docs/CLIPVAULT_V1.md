# ClipVault v1

ClipVault is the DAK text-fragment vault. A user explicitly saves a selected text fragment, can retrieve it later, edit its title or body, copy it back to the system clipboard, pin it, unpin it, or delete it.

## Shared core

The allocation-free C11 core lives in foundation/clipvault.h and foundation/clipvault.c. It is shared by the freestanding kernel service and native desktop.

The bounded core supports 128 entries. Each title is limited to 96 UTF-8 bytes and each text body to 4096 UTF-8 bytes. Pinned entries are never selected for automatic eviction. When the store is full and every entry is pinned, an add operation returns DAK_CLIPVAULT_FULL.

## Kernel integration status

The early boot kernel links the shared core and initializes duckos_kernel_clipvault_* during boot. These entry points are kernel-internal only. They are not exposed as system calls: this kernel image does not yet implement a user-mode process boundary, caller capabilities for this service, or SMP synchronization.

The kernel instance is RAM-backed. The current kernel has no writable block-device driver or persistent filesystem path, so its in-memory entries do not survive a reboot. The desktop's persistent file must not be described as kernel-disk persistence.

## Native MORA desktop

The native Qt desktop exposes ClipVault in the application catalogue and dock, with Ctrl+Shift+V as an in-window shortcut. The manager supports:

- explicit import from the current system clipboard;
- editing and saving a title and text body;
- search by title or content;
- copy-back to the system clipboard;
- pin/unpin and delete operations.

Clipboard contents are not monitored or saved automatically. This is deliberate: passwords, tokens, and other sensitive copied text should not be retained without an explicit user action.

Desktop data is stored locally as clipvault.v1.json under Qt's per-user AppDataLocation. Writes use QSaveFile so a completed save replaces the previous file atomically. The file is local to the host desktop profile and is not synchronized to a cloud service. It normally survives application and host restarts, but it is not a guarantee against profile deletion, disk failure, or uninstall cleanup.

## Build and verification

The root CMake build adds dak_clipvault_core and the dak-clipvault-core test. The freestanding kernel build links the same source into native/kernel. The native desktop adds the ClipVault dialog and its shared core to the Qt executable.

A full kernel-to-desktop persistent data path requires the later DAK storage stack: writable block-device support, a filesystem, a secured syscall/service boundary, and kernel/user-space IPC. Until those exist, kernel RAM state and desktop file state are separate instances.

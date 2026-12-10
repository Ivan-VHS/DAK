# DAK syscall ABI registry v1

**Status:** native C11 registry, argument-shape validator and host regression tests.

## Implemented ABI surface

| Number | Operation | Argument contract | State |
|---:|---|---|---|
| 1 | io.write | bounded user buffer and transfer length | implemented |
| 2 | io.read | bounded user buffer and transfer length | implemented |
| 3 | fs.open | bounded user path | implemented |
| 4 | fs.close | signed descriptor value is passed through to VFS | implemented |
| 5 | scheduler.yield | no user pointer arguments | implemented |

The registry also reserves stable names for process, IPC, network, clock and memory operations (6–13), but marks them planned. The dispatcher returns the existing ENOSYS value for these numbers; a registry entry is not a handler.

## Validation boundary

The validator checks only the syscall number's current maturity and pointer/length shape. It preserves the existing user address ceiling and transfer/path limits. It does not dereference user pointers, grant process rights, validate file descriptors or replace the capability ledger. These checks remain in the owning kernel/VFS/process boundary.

Build target: dak_syscall_policy  
CTest: dak-syscall-policy-v1

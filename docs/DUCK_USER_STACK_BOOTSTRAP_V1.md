# Duck initial user stack builder v1

**Target:** `dak_user_stack`  
**ABI:** `include/dak/process/user_stack.h`  
**Implementation:** `native/process/user_stack.c`  
**Test:** `native/process/tests/test_user_stack.c`

## Purpose and boundary

This host-testable C11 component builds a bounded x86-64 initial `argc` / `argv` / `envp` stack image inside a caller-provided, already mapped writable user stack region. It is the data-layout stage that follows static ELF64 load-plan validation.

It does **not** map pages, create a process, construct an auxiliary vector, set up TLS, enter Ring 3, install a DABI64 syscall frame or connect a scheduler. It must not be described as a working user-process launch path until a trusted kernel address-space provider and privilege-transition path are integrated and verified.

## Contract

- The caller owns and maps the writable memory region; byte zero corresponds to `stack_virtual_base`.
- The base and entire region must stay inside the configured DAK user-address range.
- The region is capped at 1 MiB; all argument and environment strings together are capped at 64 KiB.
- At most 128 arguments and 128 environment entries are accepted; each string is bounded to 4096 bytes **including its terminating NUL byte** (maximum 4095 payload bytes).
- `argv[0]` is required and non-empty. Each environment entry must use `KEY=VALUE` with a non-empty key.
- The stack pointer is 16-byte aligned. The table contains a 64-bit argument count, argument pointers, a null argument terminator, environment pointers and a null environment terminator.
- Pointers are encoded as little-endian 64-bit virtual addresses into the supplied region.
- Validation completes before destination memory changes. On failure, both the destination bytes and output layout remain unchanged.

## Layout

```text
low address / initial RSP
+----------------------------+
| argc (u64)                 |
| argv[0] ... argv[argc - 1] |
| NULL                       |
| envp[0] ... envp[envc - 1] |
| NULL                       |
| alignment padding          |
| argument strings           |
| environment strings        |
+----------------------------+
high address / stack region end
```

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_user_stack_tests --parallel
ctest --test-dir build -R "^dak-user-stack$" --output-on-failure
```

The tests cover alignment, little-endian pointers, string contents, null terminators, empty environment, invalid `KEY=VALUE` strings, invalid `argv[0]`, address bounds and the no-write-on-error guarantee.

## Remaining integration gates

A kernel provider must still enforce page permissions, ownership, mapping rollback, stack guard pages, per-process quotas, auxiliary-vector policy, architecture-correct entry state, DABI64 syscall state and scheduler admission. This component builds bytes only.

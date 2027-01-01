# Duck initial user stack builder v1

**Target:** `dak_user_stack`  
**ABI:** `include/dak/process/user_stack.h`  
**Implementation:** `native/process/user_stack.c`  
**Test:** `dak-user-stack`

## Purpose and boundary

This host-testable C11 component builds a bounded x86-64 initial `argc` / `argv` / `envp` stack image inside a caller-provided, already mapped writable user stack region. It is the next data-layout stage after the static ELF64 loader's immutable load plan.

It does **not** allocate or map pages, create a process, construct an auxiliary vector, set up TLS, enter Ring 3, install a DABI64 syscall frame, or connect a scheduler. It must not be described as a working user-process launch path until a trusted kernel address-space provider and the privilege-transition path are integrated and tested.

## Contract

- The region is supplied by the caller; byte zero corresponds to the specified virtual base.
- The base and complete region must stay inside the configured DAK user-address range.
- The region is capped at 1 MiB; the total argument and environment strings are capped at 64 KiB.
- At most 128 arguments and 128 environment entries are accepted; each string is at most 4096 bytes.
- `argv[0]` is required and non-empty. Environment entries must use `KEY=VALUE` with a non-empty key.
- The stack pointer is 16-byte aligned. The table contains a 64-bit argument count, argument pointers, a null argument terminator, environment pointers and a null environment terminator.
- All pointers written into the table are virtual addresses within the supplied region.
- Validation is completed before the destination buffer is modified. On error, both the byte buffer and output layout remain unchanged.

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

The test validates alignment, pointer/string contents, null terminators, malformed environment entries, range limits and the no-write-on-error guarantee.

## Remaining integration gates

A kernel provider must additionally guarantee page permissions, ownership, mapping rollback, stack guard pages, per-process quotas, architecture-correct entry state, auxiliary-vector policy and scheduler admission. This component is a byte-layout builder only.

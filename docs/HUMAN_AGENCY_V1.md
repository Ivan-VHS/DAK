# Human Agency — DAK Native Host Contract

The C11 module in `native/agency/` provides local reversible settings and user-authority primitives for DAK host surfaces.

## Implemented

- Revisioned settings state, what-if preview, stale protection and restore.
- Explicit rights check for read/edit/share/privileged operations.
- Confirmation gate for irreversible agent intents.
- Adaptive access profile, deterministic shared register and attention budget.
- Privacy receipt recording and subject erasure.

## Verify

```sh
make -C native/agency test
```

## Boundaries

This is a host/native contract library, not kernel enforcement. It does not grant/revoke process capabilities, enforce filesystem isolation, create network sync or implement a running desktop shell. Kernel authority requires separate syscall/process/driver enforcement and dedicated tests. No claim of completed kernel sandbox is made here.

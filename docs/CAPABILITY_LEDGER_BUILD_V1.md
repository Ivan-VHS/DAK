# DAK Capability Ledger — Build and Release Integration v1

**Status:** existing C11 kernel capability implementation is now a first-class CMake library and CTest target in this change.

The repository already contains a bounded capability ledger in `kernel/core/capability_ledger.c`. Its implementation provides kernel-authority root issuance, strict attenuation, scoped grants, byte/operation quotas, sequence-bound reservations, commit/refund, abort, cascading revocation, expiry reaping, epoch invalidation, generation-safe handles and owner-only inspection.

The previous top-level build did not compile this source file or register its dedicated test suite. This change adds:

- `dak_capability_ledger` as an explicit C11 static library target;
- `dak_capability_ledger_tests` using the existing complete native contract fixture;
- `dak-kernel-capability-ledger-v1` to CTest;
- AddressSanitizer/UndefinedBehaviorSanitizer instrumentation when `DAK_ENABLE_SANITIZERS` is enabled.

This is a build integration of existing implementation, not a claim that all planned Duck kernel, driver or hardware functions are complete. Unsupported hardware behavior remains blocked until its own implementation and target-qualified evidence exist.

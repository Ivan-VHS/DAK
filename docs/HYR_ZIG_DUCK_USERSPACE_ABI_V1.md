# Duck user-space Zig integration ABI

**Task:** `2027-01-01-hyr-zig-native-profile`  
**Owner role:** DAK repository — Duck OS kernel, platform and desktop integration.

## Supported boundary

Zig-built applications may consume Duck user-space services through documented C-compatible interfaces. The initial HopeYouRise Zig module is host-independent and does not make syscalls, open devices or load into the kernel.

A future provider adapter must declare:

- ABI version and target architecture;
- caller/callee ownership for every pointer and buffer;
- integer widths, alignment and calling convention;
- error mapping and cancellation behavior;
- thread/queue ownership and shutdown order;
- capability requirements for clock, input, surface and presentation.

Do not expose kernel internals or grant an engine process ambient device authority merely because it was compiled with Zig.

## Python exclusion

The HopeYouRise export profile excludes Python code and runtime artifacts. This is a packaging decision for that bundle, not a command to remove Python from Duck OS utilities that have independent owners.

## Acceptance

A host adapter is admitted only after a native conformance test runs against the declared ABI and the provider demonstrates clean failure when a capability is unavailable.

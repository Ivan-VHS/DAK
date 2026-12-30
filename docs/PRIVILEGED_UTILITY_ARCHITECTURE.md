# Duck privileged system utilities

## Status

The 563-entry Reaper catalogue is a request-policy catalogue, not a collection of
ready executables. As of this change, all 563 entries remain
policy-catalogued / native-adapter-required. The native readiness record tracks
every non-read operation separately. It currently reports **99 effectful
operations and zero release-verified privileged binaries**.

This is intentional. No command is marked ready merely because it parses,
passes Reaper admission, has a UI entry, or has a host-side preview.

## Trust and execution model

    Mora / CLI utility (unprivileged)
              |
              | versioned DABI64 request, caller-owned handle
              v
    Duck syscall boundary
              |
              | caller + generation + object + parameters
              v
    Kernel Capability Ledger
              |
              | reserve quota before effect; audit decision
              v
    Owning native backend
       |          |            |
     kernel     device       service
       |          |            |
    real state / hardware / service-manager API
              |
              v
    commit or abort reservation + verified result

The boundaries are deliberately separate:

- **Reaper** describes request intent, argument validation, policy and CLI
  orchestration. A successful admission is not an executed operation.
- **Kernel** owns privilege, process identity, syscall dispatch, capability
  handles, quotas, audit decisions and the final authorization check.
- **Device backend** owns typed device operations. It must resolve a live device
  generation and a driver binding before it maps or touches MMIO, port I/O, DMA
  or interrupt resources.
- **Service backend** owns service lifecycle operations through an authenticated
  IPC interface to the actual service manager. It must not translate requests
  into arbitrary shell commands.
- **Binary utilities** remain ordinary user-mode programs. Do not ship setuid
  helpers, ambient root binaries, shell wrappers or a generic "run as admin"
  escape hatch.

## Mandatory implementation gates

A mutating or privileged utility can move into ready_program_ids only after
all applicable gates pass:

1. **Native implementation.** The operation has a real C/C++ native entrypoint
   owned by the responsible subsystem. A metadata registry, policy function,
   mock, stub or host adapter is not an implementation of a kernel/device action.
2. **Authority.** The syscall/service boundary authenticates the caller and
   process generation, checks an OS-owned capability handle against the exact
   object generation and requested rights, and rejects stale or widened scope.
3. **Resource accounting.** Reserve operation/byte quota before the effect.
   Commit actual usage on success and abort/refund on failure. Check all integer
   arithmetic, offsets, lengths, handles, timeouts and state transitions.
4. **Native tests.** Test success and rejection paths independently of the Reaper
   policy layer. Include invalid identity, missing capability, stale generation,
   expired grant, wrong object, out-of-range resource, replay, quota exhaustion,
   resource contention and hardware/provider failure where applicable.
5. **Integration tests.** Exercise the real syscall, device model or service
   manager in QEMU/emulation. Hardware-only features also need hardware-in-the-loop
   qualification; emulator success is not hardware evidence.
6. **Binary build.** Compile an explicit target from native sources with strict
   diagnostics. Inspect the artifact, ABI, dependencies and privilege model.
7. **CI and release evidence.** A workflow must execute the native tests and build
   the binary target. Record source files, test files, build file, target and
   workflow in catalogs/duck-native-utility-readiness.v1.json.

The readiness validator checks that each claimed binary has a source/test file,
a declared build target, a workflow file and a matching per-utility evidence
record. It cannot replace code review or hardware qualification.

## Current native foundations and their limits

- The kernel Capability Ledger already has bounded grants, object and principal
  generations, capability attenuation, reservations, commit/abort, revocation
  and expiry. It is an authorization primitive, not a syscall dispatcher or a
  completed privileged broker.
- The C device registry has bounded records and guarded state transitions. Its
  tests prove registry invariants, not physical device reset, DMA teardown,
  interrupt rerouting or firmware operations.
- The current native service package is a host-side user-space implementation.
  It is not yet a Duck-native cross-process service manager and does not grant
  authority over kernel services.

These foundations are retained and reused. This change does not create duplicate
capability ledgers, simulate missing device operations or mislabel metadata tests
as hardware tests.

## Backend ownership

The canonical backend-family map lives in
catalogs/duck-native-utility-readiness.v1.json:

- **kernel**: process, memory, filesystem, IPC and security providers;
- **device**: device and power providers;
- **services**: service, logging and diagnostics providers;
- **package**, **toolchain** and **desktop**: their own isolated user-space
  authority boundaries.

Every provider with a write or privileged operation in the 563-entry catalogue
must be assigned to exactly one backend family. Unmapped providers fail CI.

## Local verification

    python tools/validate_privileged_utility_readiness.py --self-test
    python -m unittest discover -s tests -p "test_privileged_utility_readiness.py" -v

The native kernel, device and service workflows remain independent from this
metadata gate. Passing this readiness gate only proves that status and evidence
claims are internally consistent; it does not claim that the 99 effectful
operations are implemented.

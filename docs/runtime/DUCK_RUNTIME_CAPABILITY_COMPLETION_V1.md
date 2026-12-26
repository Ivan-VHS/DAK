# Duck Runtime Capability Completion (RCC) v1

**Status:** implementation slice in progress  
**Owner:** DAK / Duck OS  
**Date:** 2026-12-26  
**First surface:** Mora → Audio → Headphones advanced settings

## Purpose

RCC is Duck's on-demand capability completion path. When a user action requests a feature that is missing or only partially implemented, Duck should identify the gap, choose a bounded implementation plan, prepare the required source/configuration, build and verify it, attach it to the running user-space host, and resume the original action without a reboot when the change is safe to activate live.

The system must not confuse “the panel now exists” with “the hardware operation is available”. Every capability has a provider contract, an authority boundary, a verification level and an evidence-backed maturity state.

## User flow

1. Mora receives the click on **Достроить расширенные настройки**.
2. RCC checks whether the headphone capability extension is already attached.
3. The C11 generator emits a small module from a reviewed, version-controlled template. For this first slice it generates six setting descriptors, not arbitrary AI-authored code.
4. Mora writes the source atomically into the current user's application data directory.
5. A child compiler process is started with an explicit executable path and argument vector. No shell command is constructed. The build has a 60-second time limit and writes to a unique staged module path.
6. The host loads the staged shared library using Qt QLibrary, resolves duck_rcc_extension_entry_v1, and validates ABI version, descriptor count, string bounds, identifier syntax, unique IDs, setting kinds, defaults, choices and integer ranges.
7. Only after successful validation does Mora publish the controls into the current window. The currently running process is not restarted.
8. The original user action resumes: the advanced settings panel is visible, values are loaded from and saved to the user's settings profile.
9. On failure, the prior panel remains intact, the extension is not attached, the button becomes available again, and the status text reports the failure.

## What is completed by the first slice

The generated extension exposes six user preference descriptors:

| Setting | Type | Required provider capability |
|---|---|---|
| Equalizer preset | Choice | audio.equalizer.apply |
| Spatial audio | Toggle | audio.spatial.apply |
| Active noise cancellation | Toggle | audio.anc.apply |
| Microphone sidetone | Toggle | audio.sidetone.apply |
| Preferred safe-volume ceiling | Integer, 40–100 | audio.output.limit |
| Preferred sample rate | Choice, 48/96/192 kHz | audio.format.negotiate |

The values are persisted as user preferences. The current DAK tree contains a kernel PCM driver callback contract, but this change does not connect a live audio server, hardware discovery, device mixer, ANC DSP, spatial renderer, sidetone processor or format-negotiation provider. Therefore the new values do **not** claim to change physical headphones. The UI explicitly says that actual device operations require a provider that advertises and enforces the matching capability.

## Layer model

| Layer | RCC responsibility | Live activation rule |
|---|---|---|
| Kernel | Detect missing syscall/ABI mechanism, prepare versioned kernel-owned patch/module proposal | Never execute generated source in kernel; use signed, reviewed, versioned modules and kernel admission policy; reboot when required |
| Driver | Inspect device IDs, descriptors, bus and driver ABI; build signed package/profile | Bind through the existing driver manager and rollback path; no generic driver injection |
| System service | Complete a missing service operation or adapter | Stage process/image, validate contract and permissions, swap endpoint atomically |
| Mora shell | Create missing UI and interaction surfaces | Validate manifest/module ABI, attach to the current session, retain old UI until commit |
| Application | Generate missing feature adapter or settings panel | Sandboxed user-space extension with declared capabilities |
| Game | Add optional gameplay/system integration or settings | Per-game process boundary, signed manifests, resource limits and opt-in |
| SDK | Add typed adapter, schema or generated binding | Versioned contract and conformance tests before distribution |

The same RCC request/plan/build/verify/authorize/activate/recheck/execute/persist model is shared across layers. The artifact type, authority and activation policy depend on the originating layer. Kernel and driver requests cannot be smuggled through the user-space extension path.

## Trust and rollback model

- **Deny by default.** An extension cannot request a privilege merely because its source declares it.
- **No kernel hot-patching in this slice.** Generated code is only built for the Mora user-space host. Kernel and driver work remains staged for owner review, signature verification and the existing update/recovery path.
- **Reviewed generator template.** The initial generator emits a fixed, auditable descriptor module. Future AI-generated code must be isolated, reproducibly built, scanned, tested, signed and admitted under a separate policy.
- **No shell invocation.** The host starts the compiler directly with a fixed argument list. The input and output paths are under the current user's application data directory.
- **Bounded work.** Source buffer, descriptor count, text lengths, number/integer ranges and compiler timeout are bounded.
- **Two-phase publication.** A staged module is not visible to the UI until it has loaded and passed ABI validation.
- **Failure is non-destructive.** Failed builds do not replace an active extension or mutate a device; errors are shown, and the control can be retried.
- **Capability-gated device effects.** Storing an intent is not applying a device setting. A real provider must be discovered, authorized and called through a separate versioned service contract.

## Reaper and native ownership

- Reaper defines the OS policy and the lifecycle decision in kernel/runtime_capability.rpr; kernel/duck_core.rpr exposes the policy entry.
- DAK owns the OS-specific generator, extension ABI, build integration, Mora adapter and user-visible behavior.
- Pytyliki can later provide bounded native mechanisms or host supervision, but is not bypassed by Reaper policy.
- The host's CMake toolchain path is used only as an explicit compiler executable. The compiler itself and its language semantics remain owned by Reaper's repository.

## Verification

The C11 contract test verifies:
- generated source is complete and contains the extension entry point;
- buffer exhaustion is rejected;
- low-risk, no-permission user-space extensions are allowed by the hot activation gate;
- kernel, driver-risk, reboot-required and privileged requests are rejected by this gate;
- valid extension metadata is accepted;
- incompatible ABI and oversized setting counts are rejected.

The Qt path is wired into the native Mora audio panel. A full host build and a real device test remain separate evidence gates. A green C11 unit test does not prove a native boot, an attached audio service or physical ANC/equalizer support.

## Acceptance criteria

- [ ] Clicking the Mora headphone action builds the extension from the checked-in generator.
- [ ] The compiler runs without a shell and writes to a staged user-space path.
- [ ] Compiler failure leaves the original UI unchanged.
- [ ] ABI or descriptor validation failure leaves the original UI unchanged.
- [ ] A valid module attaches to the current Mora process without restarting it.
- [ ] Generated controls persist preferences and survive reopening Mora.
- [ ] No setting is described as physically applied until its device provider reports the required capability and returns success.
- [ ] Kernel/driver source is never generated and loaded through the Mora path.
- [ ] Root CMake/CTest and the native Mora target build on the relevant CI host.

## Maturity ledger

- C11 generator and metadata validator: **implemented**, pending repository CI evidence.
- Reaper policy entry: **specified in source**, pending Reaper conformance run.
- Mora Qt host integration: **implemented in source**, native Qt build/run must be verified on a Qt-enabled host.
- Runtime no-reboot activation: **implemented as a user-space shared-library attach path**, pending host runtime test.
- Actual audio device control: **not integrated**; requires the audio service/driver provider contracts listed above.
- Kernel and driver auto-completion: **architecture/policy only**, not an executable hot-patching implementation.

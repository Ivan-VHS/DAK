# Mobile Backend Foundation — DAK / DAK ANTHEM

## Decision
DAK has two distinct mobile targets: (A) DAK ANTHEM as a future mobile OS/platform port and (B) companion applications/services running on supported host/mobile operating systems. The Stage 1 kernel and Mora host shell are not represented as a completed mobile OS.

## Target architecture
- **System services:** Reaper-owned policy contracts plus narrow native platform adapters; kernel enforcement remains separate and must be proven.
- **Companion backend:** authenticated local/remote API for approved user data, app catalog/profile and diagnostics only where implemented.
- **Device abstraction:** capability-based interfaces for hardware, permissions and lifecycle; Android/iOS host APIs are not DAK kernel drivers.
- **Mobile OS port:** independent architecture/boot/runtime workstream, gated by target ABI, boot chain, memory model, drivers, graphics/input/power and device qualification.
- Never request root/jailbreak, bypass platform security, or imply control over clocks, drivers, kernel or device firmware from a companion app.

## Implementation stages and gates
1. Audit Mora, host hardware adapters, Reaper service contracts, DABI64 and kernel implementation status.
2. Split companion-service API from OS-native service/driver contracts.
3. Implement only services backed by shipped host code; expose explicit capability/status responses.
4. Add Android/iOS companion integration only after SDK and lifecycle design is verified.
5. For OS port, establish supported device matrix and reproducible boot/bring-up tests before claiming phone support.
6. Security review: least privilege, signed updates, auth, sandbox, recovery and user consent.

## Release acceptance
Stage 1 halt remains accurately described. A phone-specific port requires real boot/runtime/device validation; browser demos and host-native windows are not mobile OS proof.

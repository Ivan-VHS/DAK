# Mobile Platform Profile v1

## Product boundary

Pytyliki is a C11 processor-systems and hardware-evidence core. Mobile support should expose safe, capability-aware diagnostics and evidence consumption through native platform adapters. It must not claim that desktop-only probes or privileged counters are available on phones.

## Verified implementation baseline

- The C11 core and processor-evidence contracts are already consumed by the DAK Android native integration.
- Swift package `adapters/swift` contains a Foundation-only, Sendable RAS report decoder/validator, but currently declares macOS only.
- The Swift evidence consumer is tested separately on macOS.
- Linux EDAC and Windows WHEA evidence paths remain platform-specific; neither should be assumed on Android/iOS.
- No standalone Pytyliki Android/iOS app is present.

## Strengthening priorities

1. Keep a portable C11 API for bounded CPU, memory and evidence operations; isolate platform discovery behind capability adapters.
2. Add iOS as a supported target for the Foundation-only Swift evidence library.
3. Build/test the Swift package for iOS Simulator in CI.
4. Treat unavailable counters, thermal sources and topology fields as unknown rather than fabricated.
5. Keep all measurements opt-in, bounded, reproducible and accompanied by source, clock domain and validity.
6. Avoid background polling; use explicit caller-driven sampling and lifecycle cancellation.
7. Verify memory, CPU and battery budgets on low-end devices.

## Build and release gates

- C11: host and Android NDK compile plus contract tests for supported ABIs.
- Swift: macOS unit tests and iOS Simulator compilation of the same package.
- Device candidate: real-device permission and capability matrix, thermal throttling, suspend/resume and accessibility review.
- Release: signed artifacts, ABI compatibility record, symbols, dependency inventory and provenance.

## Not claimed

Pytyliki does not provide unrestricted CPU frequency control, firmware access or privileged hardware writes on mobile devices. The Swift evidence library is not itself a full mobile app.

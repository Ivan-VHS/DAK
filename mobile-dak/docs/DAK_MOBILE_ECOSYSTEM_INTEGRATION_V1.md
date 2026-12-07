# DAK Mobile — ecosystem capability integration

DAK owns the mobile product, enforcement and platform integration; peer repositories remain owners of their reusable engines and APIs.

| Repository | Mobile role | Integration scope and limit |
|---|---|---|
| DAK | OS policy, boot/kernel, session ABI, UI, release and capability broker | Owns all mobile integration and Android/PWA product surfaces. |
| Reaper | Policy expression and native language/toolchain | Bounded pure signed-i64 evaluator; not arbitrary .rpr execution or shell access. |
| Pytyliki | Native processor/host primitives | Read-only processor topology and memory; no fabricated utilization or temperature. |
| Kaskad | Exact K3 numeral operations and mathematical semantics | Canonical signed-i64 adapter; not arbitrary precision or proof assistant. |
| OPlague | Device/package evidence and inspection | Typed read-only summary, digest/count validation; no driver/package installation or signature trust claim. |
| VentuSample | Offline audio asset/PCM preview | Bounded deterministic offline PCM; no live DAW, kernel audio route or real-time host. |
| MEMENTO | Native language interoperability examples | Reference/conformance evidence only until a reviewed adapter and ABI tests exist. |
| Ynifed | Reaper language design and bridge conventions | Design/conformance input; no duplicate compiler/runtime embedded on the phone. |

## Capability broker v1

The C11 capability policy primitive checks an exact allowlist, authenticated session epoch, grant expiry, per-grant call quota and request payload bound. A fixed 32-entry audit ring records accepted and rejected requests without dynamic allocation. Revoking all grants advances the epoch and invalidates outstanding requests.

**Security boundary:** this is not authentication, cryptographic identity verification, an Android permission manager or kernel IPC. The trusted platform host must authenticate the peer, bind the epoch, obtain user consent and serialize access. It must fail closed if those steps are absent. No capability grants arbitrary shell, root, bootloader, driver loading, radio writes or unrestricted filesystem access.

## Hardware and release truth

ARM64 boot, EL1 MMU, GIC, DTB, secure boot, mobile radio isolation and DAK-FS remain OS/firmware milestones. An Android APK or browser PWA does not prove those facilities. The first bootable target requires a named SoC/device tree, boot-chain access, vendor licensing review, recovery path and physical-device validation. Keep companion delivery separate from the bootable OS track.

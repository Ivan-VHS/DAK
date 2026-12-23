# DAK ANTHEM iPhone boot contract v1

## Purpose

Define the safety and proof requirements for a future iPhone boot chooser. This is a design contract, not an executable iBoot patcher or firmware installer.

## Required boot states

| State | Meaning | Allowed operation |
|---|---|---|
| stock | Apple's normal startup path | Continue with the normal iOS boot chain |
| probing | Read-only hardware and firmware identification | Read identifiers required for matching; redact personal identifiers |
| research-only | A public research path exists but DAK is not qualified | Display limitations and stop |
| companion-only | No verified alternate-OS path exists | Offer the DAK iOS companion/PWA only |
| qualified-dualboot | Exact board and firmware have passed all DAK release gates | May expose a boot choice only through a separately reviewed device adapter |
| recovery-required | Verification, health check or rollback failed | Stop alternate boot and direct to documented stock recovery |

## Selection invariants

1. The stock iOS entry is never overwritten or hidden.
2. A DAK entry is absent unless the exact board identifier, SoC, firmware build and signed DAK image manifest match.
3. The boot manager never infers support from the marketing model name alone.
4. Unknown, malformed, stale, or contradictory identity data is denied.
5. A tethered session is never labelled persistent dual boot.
6. The installer and target probe are read-only in v1.
7. No ECID, serial number, account identifier or private user data is persisted in the compatibility report.
8. No exploit payload, Secure Boot bypass, SEP modification, baseband modification, or partition write is part of this contract.
9. A successful kernel hand-off is not a release pass until display, touch, storage, suspend/resume, power, recovery and reboot are independently validated.
10. A health-check failure must preserve a route back to the stock iOS system.

## Signed target image manifest

A future image manifest must include:

- contract and manifest version;
- exact board identifier allowlist;
- exact SoC family and CPU ABI;
- minimum and maximum qualified firmware build;
- image digest and signing identity;
- kernel ABI and driver capability profile;
- rollback/security epoch;
- recovery image or documented stock recovery route;
- source commit, toolchain lock and SBOM digest;
- device-level evidence identifiers.

The verifier must reject missing signatures, unknown signing identities, digest mismatches, target mismatch, stale epochs and unqualified firmware. The v1 registry intentionally has no signed bootable iPhone image.

## Local boot chooser acceptance

A genuine on-device chooser is accepted only when it:
- runs before the selected OS;
- remains available after a complete power-off/on cycle without a tethered research host;
- can launch Apple's unmodified stock iOS path;
- can launch a DAK image qualified for that exact board/firmware;
- has a verified recovery and rollback route;
- does not claim support for other devices by extrapolation.

Until then, display the honest result: **DAK ANTHEM companion available; native iPhone dual boot not qualified**.

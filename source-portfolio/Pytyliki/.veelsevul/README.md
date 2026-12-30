# Veelsevul AppGuard v1


> Component contract for **Pytyliki** · reviewed 2026-11-27 UTC · [Project README](../README.md)

This directory contains the shared repository/runtime security contract for Pytyliki.

## BAV suite role

Veelsevul is the **application-policy / AppGuard component** of the Ivan-VHS BAV suite, not an endpoint malware scanner. The canonical endpoint file engine and suite component map are maintained in [DAK](https://github.com/Ivan-VHS/DAK/blob/main/docs/BAV_REPOSITORY_INTEGRATION.md). Keep this repository's C11 runtime and local call-site evidence here; do not copy malware signature feeds or convert AppGuard registry levels into malware detections.

## Coverage model

- **66 repository rules**: A-01..A-15, M-01..M-15, Я-01..Я-15, K-01..K-15 and O-01..O-06.
- **666 application controls**: L001..L666, split into six echelons of 111 controls each.
- Every AppGuard level links to repository rules; the reverse mapping is validated.
- Verdicts: `allow`, `quarantine`, `deny` and `degrade`. The default is `deny`.

The registry is a policy model, not evidence that all 666 controls are active in application code.

**Maturity note (2026-12-02):** registry coverage, bidirectional mapping validation and the portable C11 runtime are separate from application enforcement. The wired WAV-ingress check documented below is a specific integration point; it does not activate every AppGuard control.

## Echelons

| Range | Boundary |
|---|---|
| L001–L111 | Hardware, kernel, process, memory, concurrency and runtime foundation |
| L112–L222 | Ingress, parsers, encodings, paths and deserialization |
| L223–L333 | Identity, authentication, authorization, sessions and cryptography |
| L334–L444 | Persistence, transactions, caches, queues, privacy and recovery |
| L445–L555 | Network, external services, plugins, IPC and software supply chain |
| L556–L666 | Audit, telemetry, quotas, abuse handling, degradation and correlation |

## Runtime API

The dependency-free C11 ABI in `runtime/appguard.h` and `runtime/appguard.c` provides payload and collection ceilings, identifier allowlists, relative-path traversal rejection, explicit authorization decisions and structured audit callbacks.

Build and execute the smoke tests:

~~~sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror \
  .veelsevul/runtime/appguard.c \
  .veelsevul/runtime/test_appguard.c \
  -o /tmp/veelsevul-appguard-test
/tmp/veelsevul-appguard-test
~~~

## CI contract

`.github/workflows/veelsevul-appguard.yml` validates the registry, bidirectional mappings and exception expiry; compiles/runs the C runtime tests; and scans changed text files for high-confidence credential signatures and hidden Unicode format controls.

## Enforcement boundary

**A registry entry is not automatically an active security mechanism.** A level is active only after its check is connected to a real application call site or configuration, emits evidence, and has a passing test. The current integration establishes the common policy, CI gate and portable runtime primitives; it does not claim every application subsystem is already rewired.

The runtime library does not independently configure OS sandboxes, TLS, identity providers, cryptographic key storage, databases, plugin processes or network policy. Those integrations remain owned by their respective application layers and must use the mapped AppGuard controls.

## Exceptions

No exceptions are pre-authorized. Each exception requires an owner, reason, approver, exact rule scope, creation date and expiry within 30 days. Expired or malformed exceptions fail validation.

## Wired application boundaries

- `src/dsp.c::pl_audio_load_wav` invokes AppGuard L192 / A-09 before parsing WAV bytes. The enforced cap is the existing 32 MiB WAV limit; rejected inputs produce a redacted stderr event. The check runs during file ingestion, not in the realtime DSP path.
- The C11 runtime is compiled into `pytyliki_core` by the root CMake target.

The wired boundary above is specific evidence; it must not be generalized into a claim that all AppGuard levels are enforced.

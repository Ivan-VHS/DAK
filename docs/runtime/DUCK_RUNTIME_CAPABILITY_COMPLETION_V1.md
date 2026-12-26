# RCC Headphone Vertical Slice — implementation addendum

**Date:** 2026-12-26  
**Repository:** Ivan-VHS/DAK  
**Pull request:** #997  
**Scope:** Mora user-space profile preferences; no kernel or driver patching

This addendum records the first implementation slice for the canonical RCC architecture in [RUNTIME_CAPABILITY_COMPLETION_V1.md](../RUNTIME_CAPABILITY_COMPLETION_V1.md). It does not replace that system specification.

## Click-to-attachment path

1. The user opens the audio surface in Mora and presses **Достроить расширенные настройки**.
2. Mora prepares a bounded C11 source file from the checked-in RCC template.
3. The source is written atomically to the current user's application-data directory.
4. Mora starts the configured C compiler directly using QProcess and a fixed argument vector; no shell is involved. The compiler has a 60-second time limit.
5. The resulting shared library is loaded by the Mora process. The host resolves the ABI v1 entry point and validates extension version, descriptor count, bounded strings, identifier syntax, uniqueness, setting types, default values, choice options and integer ranges.
6. Only after metadata validation does Mora insert the six controls into the existing audio panel.
7. Preference changes are saved with QSettings. The panel is connected without restarting Mora or rebooting Duck.

## Generated settings

| Preference | UI type | Future provider capability |
|---|---|---|
| Equalizer preset | Choice: Flat / Warm / Vocal / Custom | audio.equalizer.apply |
| Spatial audio | Toggle | audio.spatial.apply |
| ANC preference | Toggle | audio.anc.apply |
| Microphone sidetone preference | Toggle | audio.sidetone.apply |
| Preferred output ceiling | Integer 40–100 | audio.output.limit |
| Preferred sample rate | Choice: 48/96/192 kHz | audio.format.negotiate |

These values are preferences, not evidence of hardware support. The audio service and driver do not yet advertise or implement these provider capabilities. The UI says so explicitly; no device writes are issued.

## Trust boundary

The first generator emits a fixed reviewed metadata module rather than arbitrary model output. The native host compiles it into a user-space shared library. The generated code is not loaded into kernel space. This version does not yet include a hardened compilation sandbox, source/binary provenance admission, general module registry generations, health-check rollback or broker-enforced service calls. Those remain requirements from the canonical RCC design.

## Evidence recorded

- The C11 generator/validator and contract tests were compiled locally with strict warning flags and passed.
- The generated C module was separately built as a shared library; its ABI entry symbol was confirmed.
- The repository's PR checks are the authoritative next integration gate.
- No Qt6Widgets package was present in the local container, so native Mora compilation and an interactive runtime test were not performed here.
- No real audio service/driver was attached, so hardware-backed settings remain explicitly unimplemented.

See [the implementation conversation record](../threads/2026-12-26-rcc-headphones.md).

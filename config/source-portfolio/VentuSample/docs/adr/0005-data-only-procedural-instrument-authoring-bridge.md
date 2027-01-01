# ADR-0005: Data-only procedural instrument authoring bridge

- **Status:** Proposed implementation decision
- **Date:** 2026-12-21
- **Scope:** VentuSample procedural instruments, authoring tools and offline render integration

## Context

The product's declared audio implementation remains C++20, with bounded C11 compatibility DSP. New general product logic is owned by Reaper, and new generic native mechanisms are owned by Pytyliki. The repository does not permit an unreviewed third-language runtime to execute inside the audio engine. Its plugin host also does not load arbitrary DLL/SO payloads.

The requested C# procedural-instrument generator is useful as a bounded authoring tool, but placing managed C# execution in the audio callback would violate the real-time boundary and current language/runtime policy. The project also has not configured the Steinberg VST3 SDK or host qualification.

## Decision

Allow one narrowly scoped C# utility under `tools/InstrumentForge` for offline creation of versioned, data-only VTI instrument recipes.

- The C# utility has no third-party runtime packages, no network dependency and no shell execution.
- Its only product output is a bounded `.vti` data file written to an explicit output directory. Existing files are not overwritten.
- The C++20 Ventu renderer owns recipe validation, voice synthesis, seeding, audio buffers and output.
- The native parser treats recipe files as untrusted input, validates exact fields and hard limits before synthesis, and rejects unknown versions.
- The C# tool is not loaded by the desktop app, not registered as a runtime plug-in and not invoked from the audio thread.
- Existing six timbres and deterministic render streams remain compatible; the new instrument uses its own seed domain.

This is a tooling exception, not approval for C# as a general product or DSP language and not a managed plug-in execution framework.

## Consequences

Ventu can generate and select high-detail procedural instruments without changing its audio-runtime ownership or introducing arbitrary code loading. The native core remains portable and offline. A future VST3 module must be implemented as a separate SDK-backed native adapter that calls the same qualified DSP implementation; this ADR does not declare VST3 support or a built plug-in binary.

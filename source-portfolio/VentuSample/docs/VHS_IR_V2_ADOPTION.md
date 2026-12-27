# VHS-IR v2 adoption — VentuSample

**Role:** audio-domain operations, DSP graph execution, sample processing and offline rendering.  
**Current status:** native C/C++ engine and DSP sources exist; a complete VHS-IR v2 audio producer/backend is not claimed.

## Canonical contract

All executable cross-language modules target **VHS-IR v2**. Reaper owns its semantic contract; the machine schema is [v2 IR schema](https://github.com/Ivan-VHS/Reaper/blob/main/language-fabric/v2/ir.schema.json), and the normative design is [VHS-IR v2 — Unified Executable IR](https://github.com/Ivan-VHS/Reaper/blob/main/docs/VHS_IR_V2_UNIFIED_EXECUTION.md). The shared opcode and repository/language registries are maintained in the Reaper repository under `language-fabric/v2/`.

A repository adapter must preserve the source language's observable behavior, source-byte spans, type identity, evaluation order, errors, ownership/lifetime, effects, ABI and resource limits. An adapter is not complete because a parser accepts a file or because a source-language name appears in a manifest.

## Required adapter lifecycle

1. Identify the exact language, version, dialect, compiler/toolchain and source digest.
2. Parse using the language's authoritative frontend and retain UTF-8 byte source maps.
3. Build a typed semantic model; preserve the source language's runtime profile.
4. Lower only supported constructs into registered VHS-IR v2 operations.
5. Run structural, CFG/dominance, type, effects, ownership, exception, concurrency and target-ABI verification.
6. Execute through a qualified VHS VM or backend and compare against the authoritative language runtime.
7. Publish conformance evidence and the exact implemented feature matrix.

Unverified constructs must fail closed or stay outside the executable module. They must not be silently replaced with a similar-looking operation.

## Existing implementation anchors

- `src/` — C++20 application, audio graph and engine surfaces.
- `src/native_dsp/` — native DSP implementation boundary.
- `src/reaper_expression.cpp` / `.hpp` — existing Reaper-facing expression integration.
- `CMakeLists.txt` and test fixtures — native build and behavioral evidence.

## Audio IR requirements

Audio values must be typed by sample format, channel layout, frame count, sample rate and timebase. Graph nodes declare inputs/outputs, latency, state lifetime, side effects and deterministic/ nondeterministic behavior. Connections are checked for type compatibility and graph legality. Resource lifetime and buffer ownership must be explicit.

Keep two independent effect classes:
- `audio.offline` for deterministic or bounded rendering, analysis, slicing, generation and export.
- `audio.realtime` for callback-driven processing with strict allocation, locking, blocking-I/O, deadline and xrun constraints.

Offline success does not prove realtime safety. The VM may execute offline audio operations, while realtime graphs require a backend specifically qualified for the callback contract. A generic interpreter, allocator or host bridge must never be inserted into a realtime audio callback without evidence.

## VentuSample responsibilities

Publish the audio opcode/type extension, source-to-IR semantic bridge, graph verifier, offline reference execution, C++/C native lowering and differential fixtures. Preserve the existing engine and DSP ownership until the same feature set passes the new path; do not replace functioning DSP with placeholder IR calls.

## Acceptance gates

Require golden PCM comparisons, deterministic seed replay, sample-format/overflow boundaries, channel/layout validation, buffer lifetime tests, graph-cycle/delay verification, offline VM/native parity and separate realtime allocation/lock/deadline/xrun tests.

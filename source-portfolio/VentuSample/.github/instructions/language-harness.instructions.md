---
applyTo: "**/*.cpp,**/*.hpp,**/*.c,**/*.h,**/*.py,**/*.rpr,**/*.vas,**/*.lua,**/*.swift,**/*.mjs,**/*.js,**/*.sh,**/*.qss,**/*.css,**/*.html"
---

# VentuSample — language-aware engineering harness

Read `AGENTS.md`, `.github/copilot-instructions.md`, DSP contracts, pack schema and copyright/provenance policy before editing.

## Language ownership and rules

- **C++20 (`.cpp`, `.hpp`)** owns the native DSP/core and workstation engine. Preserve real-time safety where applicable: no unbounded allocations, blocking I/O or unpredictable locks on audio callbacks. Keep ownership and thread cancellation explicit.
- **C11 (`.c`, `.h`)** owns the portable DSP primitives and stable native boundaries. Check buffer sizes, channel/frame arithmetic, alignment, aliasing, clipping, denormals and lifetime.
- **Python (`.py`)** owns offline orchestration, deterministic generators and preservation/validation tools. Seeded outputs must remain reproducible and independent of wall-clock time or machine paths.
- **Reaper (`.rpr`)** is the integration/policy layer. Do not move Ventu-owned DSP algorithms into Reaper or create duplicate audio engines.
- **Lua (`.lua`)** owns only existing scripting/adapter surfaces; keep scripts deterministic and avoid host-specific hidden side effects.
- **Swift (`.swift`)** and **JavaScript/MJS (`.js`, `.mjs`)** are integration/UI/evidence surfaces; validate all serialized parameters and retain a clear boundary to native DSP.
- **Shell (`.sh`)** is packaging/build glue; quote paths and verify artifact hashes.
- **QSS/CSS/HTML** are UI only. Keep accessibility, reduced motion, and background-load constraints; a visual preview is not DSP evidence.

## Eval-driven audio verification

- Test fixed seeds, repeatability, sample rates, channel layouts, empty/short/long inputs, malformed metadata, clipping and boundary parameter values.
- Compare rendered hashes or numeric envelopes only where the expected determinism contract defines them; do not invent listening claims.
- Run the existing Python tests and native CMake/CTest matrix. Run Qt UI tests separately from engine/DSP tests.
- For C/C++, include sanitizers and at least one test for buffer lifetime/size handling when changing memory paths.
- Report exact commands and results. Do not claim real-time safe, lossless or deterministic behavior without tests for the affected path.

Keep copyright/source attribution and licence provenance attached to imported or generated material. Never introduce hidden network access, telemetry or sample uploads.
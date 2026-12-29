# Five Development Directions — Pytyliki Adaptation

**Reviewed:** 2026-12-01  
**Product owner:** C11 processor-systems workstation, bounded native compute and platform diagnostics  
**Status:** implementation roadmap grounded in current source, CMake targets and tests

## 1. Product boundary

Pytyliki is a local-first C11 workstation for understanding a host processor, measuring bounded workloads, inspecting memory and target contracts, and providing reusable native compute/DSP primitives. It is not a general-purpose operating system, a driver installer, a firmware flashing station or a second implementation of the Reaper language.

The five source directions are adapted to the actual ownership model:

- Pytyliki owns native processor, memory, compute and low-level platform primitives.
- Reaper owns language semantics, application policy and high-level orchestration.
- The OS or a separately qualified hardware service owns privileged device/driver operations.
- VentuSample owns sample synthesis, DSP graph policy and mastering workflows.
- Pytyliki's audio companion may provide bounded shared kernels and read-only analysis behind an explicit interface.

### Evidence vocabulary

| Status | Meaning |
|---|---|
| **Implemented** | Exact behavior exists in source and has a passing test/operational check |
| **Partial** | A bounded subset exists; limits and exclusions are explicit |
| **Planned** | No implementation evidence yet; acceptance work is listed |
| **Not a product responsibility** | Another component owns the operation |

A CPU catalogue entry, target profile, QCS token, simulated register or ABI declaration does not prove that a physical device was accessed.

## 2. Direction A — Driver and device work

**Pytyliki role:** read-only host evidence and validated low-level target contracts.  
**Not Pytyliki's role:** install/update/uninstall drivers, manipulate the driver store, sign packages, flash firmware or repair a non-booting OS.

### Current baseline

- Processor discovery uses platform APIs and CPUID where supported; x86 feature flags are separated from OS-enabled vector state (XCR0/OSXSAVE).
- Embedded profiles describe reference Flash/SRAM ranges and compiler settings.
- The low-level C11 contract validates target descriptors, memory maps, region permissions, bus capability grants and bounded IRQ registry declarations.
- QCS lexes/parses hardware-domain source into a bounded AST/JSON representation; it does not execute it.
- The register bank and bus APIs are contracts/test backends. No generally qualified physical MMIO backend is delivered.

Evidence: `src/processor.c`, `src/processor.h`, `src/low_level_contract.h`, `src/low_level_contract.c`, `src/embedded.c`, `src/qcs.h`, `docs/EMBEDDED_C.md`, `docs/HARDWARE_RULE_ENGINE.md`.

### Work plan

**[P0] Keep all inspection read-only and evidence-attributed.**
- Preserve detected, estimated, simulated and unknown values as distinct quality states.
- Report the source API, platform, timestamp/window, target identity confidence and unavailable fields.
- Validate imported device/target profiles before they reach memory-map or rule evaluation.
- Keep MMIO write, clock and power requests denied unless an explicit test/host backend and capability grant are supplied.

**[P1] Add a read-only driver/device evidence inventory only if it serves the workstation.**
- Windows: enumerate device identity and bound driver metadata through supported SetupAPI/Configuration Manager APIs.
- Linux: read device/driver symlinks and module metadata from `/sys`; do not invoke modprobe, dkms or package managers.
- Represent Hardware IDs, bus, current binding, version/provider when exposed, problem state and evidence source as optional fields; unknown must remain unknown.
- Add privacy controls and stable redaction for serial numbers and machine-specific identifiers.
- Compare snapshots and explain evidence changes without recommending an unverified replacement package.

**[P2] Add package/signature evidence, not installation.**
- If a separate scope is approved, inspect detached signatures/catalog metadata and hashes using platform trust APIs.
- A valid signature does not certify that a driver is safe or non-vulnerable.
- Installation, update, rollback, blocklist enforcement and recovery remain in a dedicated privileged driver product/service.

### Acceptance

1. Normal profiling performs no driver, firmware, clock, voltage, power or device-register writes.
2. Missing platform APIs produce an explicit unavailable/unknown field, not a guessed value.
3. Device/driver inventory can run offline and does not launch subprocesses.
4. Untrusted profiles are bounded and rejected on invalid IDs, ranges, lengths or overflow.
5. No driver mutation operation is exposed by the workstation CLI/GUI.

## 3. Direction B — Processor and compute workstation

**Priority:** this is Pytyliki's primary product direction.

### Current baseline

- Read-only CPU vendor/model, logical processor count, architecture and physical/available memory snapshot.
- x86 CPUID feature discovery with OS-managed vector-state checks; AVX/AVX2/AVX-512 are not inferred from hardware flags alone.
- Bounded integer, memory and matrix benchmark suite with checksums and integrity indication.
- Typed/strided memory views, overflow-checked slices, caller-owned arenas, marks/rewind and fixed-block pools.
- Native vector/geometry, compute, benchmark statistics and system-array utilities.
- Reproducible C11 core, portable CLI and Windows-only GUI; C ABI v1 uses explicit fixed-width contracts.

Evidence: `src/processor.c`, `src/processor.h`, `src/memory.c`, `src/metric_geometry.c`, `src/compute_ops.c`, `src/benchmark_stats.c`, `src/interop.h`, `CMakeLists.txt`.

### Work plan

**[P0] Trustworthy processor evidence.**
- Separate CPU hardware capabilities from OS-enabled usable capabilities and compiler-target availability.
- Record architecture, vendor/model, logical CPU count, memory totals, probe availability and source quality in versioned reports.
- Keep workloads bounded: iteration, memory, pass, duration and output limits must be explicit.
- Preserve checksums, run metadata and integrity status; do not rank CPUs from one local run.

**[P1] Improve topology and repeatability.**
- Add cache hierarchy and topology fields only where platform APIs provide reliable evidence.
- Record benchmark warm-up, repetitions, sample distribution, environment and thermal/power caveats.
- Add robust comparisons using median, percentiles, dispersion and MAD; retain raw observations.
- Add scalar reference kernels before SIMD. Benchmark gates must detect regressions without becoming machine-specific hard claims.

**[P2] Add capability-gated acceleration.**
- Runtime dispatch only after CPU feature bits and OS state have been checked.
- Keep scalar implementations as correctness oracle.
- Compare optimized kernels with scalar outputs across edge cases, misalignment, tails, finite/non-finite inputs and target architectures.
- Treat GPU/accelerator backends as optional adapters, not a silent dependency.

### Acceptance

1. Unsupported features are never reported as usable.
2. Benchmark outputs contain sufficient context to reproduce or qualify a comparison.
3. Memory APIs reject overflow, out-of-range, wrong-type, read-only and invalid-alignment cases without partial output mutation.
4. SIMD code cannot execute unless the required CPU and OS state are available.
5. CLI, GUI, C ABI and Reaper adapters use the same native core contracts.

## 4. Direction C — Language and native ABI integration

**Pytyliki role:** implement bounded native primitives callable by Reaper. It does not own a second grammar or application-policy language.

### Current baseline

- The product is implemented in C11 with CMake, native CLI/Win32 GUI, CTest and a versioned C ABI.
- QCS is a separate hardware-domain syntax inspection frontend; it is not a general-purpose programming language or Reaper replacement.
- Reaper can load an explicitly selected Pytyliki library path with opt-in native FFI and validate ABI v1 symbols.
- The cross-repository example calls vector norm/dot/distance/orthogonality and reads plugin metadata.
- The current C ABI and its supplemental validation tools do not establish a self-hosting Pytyliki language runtime.

Evidence: `src/interop.h`, `src/interop.c`, `src/qcs.h`, `docs/REAPER_LANGUAGE_INTEGRATION.md`, `automation/reaper/processor_metrics.rpr`, `docs/REAPER_PYTYLIKI_ONLY_TARGET.md`.

### Work plan

**[P0] Keep the boundary small and stable.**
- Reaper remains the canonical language for source semantics, control flow, type/effect policy and orchestration.
- Pytyliki exports native numerical, memory, processor and approved hardware-contract operations through versioned ABI functions.
- Use fixed-width fields, explicit structure size/version, caller-owned buffers, checked lengths, documented ownership and stable error codes.
- Load only an explicitly selected trusted library path; no PATH probing, implicit plugin loading or hidden dynamic search.

**[P1] Improve native interoperability.**
- Add ABI conformance vectors for 32/64-bit hosts, structure offsets, alignment, short buffers, invalid versions and non-finite inputs.
- Expose source-independent diagnostics through the versioned diagnostics ABI.
- Add an explicit audio-buffer contract only for approved shared kernels; do not pass C compiler-dependent structures as wire formats.
- Maintain end-to-end Reaper VM integration tests against the real shared library.

**[P2] Expand target-native tooling only with an approved language specification.**
- Do not create a second Reaper grammar or duplicate application policy.
- If a future Pytyliki-authored toolchain is separately authorized, it needs its own normative language decision, parser/compiler/runtime ownership and parity gate before migration of native modules. Until then, C11 is the current implementation language and Reaper remains the source-level orchestration layer.

### Acceptance

1. Every ABI function validates version, size, pointer/length pairs, dimensions, finite values and capacity.
2. Caller-owned output is unchanged on failure where the API promises transactional output.
3. Native library load is explicit, opt-in and version-checked.
4. Reaper integration tests invoke the same shared library produced by CMake.
5. Neither repository claims that ABI metadata equals kernel service availability.

## 5. Direction D — Operating-system and embedded platform diagnostics

**Pytyliki role:** inspect the host platform and model embedded targets safely.  
**Not Pytyliki's role:** become a bootable OS, replace a kernel, manage services, change startup policy or install system drivers.

### Current baseline

- Portable C11 core and CLI support Windows/Linux; Win32 GUI is Windows-only.
- CPU and memory discovery uses available platform APIs.
- Embedded profiles provide reference target/compiler/memory data and Flash/SRAM budget calculations.
- The low-level contract defines address width, endianness, regions, capability masks, bus callbacks and IRQ handler constraints.
- The kernel-control model simulates state transitions, timer wrap, pressure decisions, cooperative quotas and bounded tracing; it does not context-switch or install interrupt handlers.

Evidence: `src/core.c`, `src/processor.c`, `src/embedded.c`, `src/embedded_kernel.c`, `src/low_level_contract.c`, `docs/EMBEDDED_C.md`.

### Work plan

**[P0] Make host capabilities explicit.**
- Maintain a platform capability matrix for CPU, memory, timing and available device metadata probes.
- Isolate OS-specific calls behind small adapters; return unavailable when a platform cannot provide a field.
- Keep collection read-only and avoid hidden network/process/shell activity.
- Keep reference MCU profiles clearly labelled as reference, not vendor-certified board support.

**[P1] Strengthen target simulation and evidence.**
- Add memory-map fixtures for overlapping, out-of-range, misaligned and permission-conflicting regions.
- Extend IRQ contract tests for bounded/no-block/no-allocation rules and capability denial.
- Add cross-platform report parity tests while allowing documented probe differences.
- Add QEMU-based tests only for a named target image/toolchain and only after an executable firmware artifact exists.

**[P2] Connect to trusted OS services.**
- A Duck OS adapter may consume Reaper's versioned system ABI, but Pytyliki remains a native client/primitive provider.
- Real MMIO, DMA, IRQ, clock or power backends need a separately qualified kernel driver/HAL, sender identity, capability enforcement, barriers and hardware tests.
- OS update, recovery, bootloader, filesystem and desktop-shell development belong to the OS repository.

### Acceptance

1. Profiling works without administrator privileges wherever the OS permits the read-only query.
2. A denied or unsupported host capability is surfaced without fallback to a write or privileged operation.
3. Simulated and observed evidence have distinct provenance labels.
4. Embedded estimates are never described as physical-board qualification.
5. Physical backend support requires a named target, test procedure and independent qualification evidence.

## 6. Direction E — Sample generation, audio analysis and mastering boundaries

**Pytyliki role:** bounded native buffer analysis and, where useful, reusable DSP kernels.  
**Generator ownership:** VentuSample owns synthesis, sample recipes, processing graph, mastering policy, pack generation and DAW-oriented exports.

### Current baseline

- `pytyliki_audio_dsp` is a separate offline C11 companion library.
- `pytyliki_audio_analyze_v1` accepts a caller-owned interleaved mono/stereo float buffer, 8–192 kHz, up to two channels and a bounded frame count.
- It reports sample peak, RMS, crest factor, channel RMS/DC, Mid/Side RMS, stereo correlation, descriptive first-order low/mid/high band RMS and over-full-scale sample count.
- The analyzer is read-only, synchronous, allocation-free and does not retain caller pointers.
- It is **not** a WAV/AIFF/FLAC decoder, sample generator, true-peak meter, LUFS/EBU loudness meter, limiter, compressor or real-time audio engine.

Evidence: `src/audio_dsp.h`, `src/audio_dsp.c`, `tests/test_audio_dsp.c`, `docs/AUDIO_DSP_CORE_V1.md`.

### Work plan

**[P0] Preserve safe measurement semantics.**
- Keep analysis bounded, read-only and transactional: invalid shape or NaN/Inf input must not partially overwrite the report.
- Define sample format, channel layout, frame bounds and caller ownership exactly.
- Report sample peak and true peak as different concepts; do not label current sample peak as dBTP.
- Do not use integrated LUFS as the primary target for very short one-shots. Short transients need peak, RMS/attack-window and set-relative measurements; long loops/program material may use a separately qualified loudness implementation.

**[P1] Add independently verifiable audio primitives.**
- Numeric fixtures for DC estimation/removal, fades, gain, buffer copy/mix, filters and deterministic resampling.
- A processing ABI must declare format, layout, maximum frames, latency, state ownership, reset behavior, in-place/overlap rules and failure semantics.
- Add oversampled true-peak analysis only with a documented filter/oversampling method and reference vectors.
- Add mastering functions only after tests for peak ceilings, NaN/Inf, transient preservation, mono compatibility and bypass identity.
- Keep generation and recipe policy in VentuSample.

**[P2] Accelerate only after scalar correctness.**
- Add SIMD dispatch after runtime feature/OS-state validation and scalar equivalence tests.
- Preserve deterministic offline rendering across chunk sizes and worker counts if a renderer consumes these kernels.
- Provide a stable shared ABI for VentuSample only when the required audio functions are implemented and versioned.

### Acceptance

1. Malformed buffers and non-finite input fail without output mutation.
2. The input buffer remains byte-identical after analysis.
3. Sample peak is never reported as true peak or loudness.
4. One-shot and long-form loudness policies are separate.
5. DSP processing has scalar golden vectors and defined numerical tolerances before SIMD.
6. Pytyliki does not claim sample generation/mastering until a renderer and the complete processing chain exist in the owning product.

## 7. Cross-repository contract: Pytyliki ↔ Reaper ↔ VentuSample

| Responsibility | Owner | Interface rule |
|---|---|---|
| Language syntax, semantics, diagnostics and high-level workflows | Reaper | Canonical source language; no duplicate application DSL in Pytyliki |
| CPU, memory, compute and native target primitives | Pytyliki | Versioned C ABI; caller-owned buffers and explicit capability checks |
| Driver install/update/rollback and privileged hardware access | Trusted OS/driver service | Not exposed as generic workstation commands |
| Sample generation, recipes, DSP graph, mastering and exports | VentuSample | May consume approved Pytyliki kernels through a separately versioned audio ABI |
| Host/device test backends | owning adapter | Simulated by default; physical access requires target qualification |

The existing Reaper integration exercises Pytyliki ABI v1 for four vector operations. The audio companion is a separate static library and is not silently loaded by the general-purpose FFI. No current integration demonstrates audio rendering or privileged device access.

## 8. Delivery order

1. **Processor evidence:** CPU/OS feature separation, provenance, bounded benchmark reports and memory regression coverage.
2. **Low-level contracts:** target/memory-map validation, MMIO/IRQ capability denial and simulated backend coverage.
3. **Interop:** stable ABI layouts, diagnostics, explicit library selection and Reaper integration tests.
4. **Host/device evidence:** read-only inventory behind platform adapters, only when product scope justifies it.
5. **Audio primitives:** improve the separate analysis/compute library with numeric references; integrate with VentuSample rather than duplicating its generator.

A direction moves to Implemented only when its source, tests and CI show the exact behavior. Do not treat planned adapter interfaces, catalogues, reference MCU profiles, reserved syntax or analysis-only audio APIs as completed production functionality.

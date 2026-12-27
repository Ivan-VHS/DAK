# VentuSample — CrateGraph Production Atlas 2026

> **Status:** design/content proposal dated 2026-12-13. This document does not claim the proposed capabilities are already implemented or released.

![VentuSample — CrateGraph Production Atlas 2026](EVOLUTION_ATLAS_2026-12-13.svg)

## Purpose and decision

VentuSample is the sole owner of audio generation, sample processing, DSP, musical analysis and production assets in this repository portfolio. The next step is to make CrateGraph the shared source of truth for editing, rendering, pack cohesion and reproducibility.

**Design thesis:** A pack should sound related, remain editable and carry enough provenance to recreate it.

## Proposed capability package

### 1. CrateGraph Session Identity

Give every project a stable crate ID, source fingerprints, engine revision, parameter snapshot, seed stream, graph digest, sample rate and render profile. Separate creative-session identity from an individual print.

**Acceptance direction:** A changed source, plug-in version, route or render setting produces a new receipt; the prior receipt remains immutable.

### 2. Non-Destructive Chop Desk

Store source-relative slice positions, transient candidates, user markers, fades, loop boundaries and pitch/playback mode. Preserve source media and support reversible edit history.

**Acceptance direction:** Support zero-crossing-aware edits and short crossfades; never silently truncate a transient or alter source media.

### 3. Pocket and Variation Engine

Represent tempo maps, meter, swing, microtiming, pattern cycles, humanization bounds and variation seeds as explicit lanes. Use per-lane constraints so groove variation remains intentional.

**Acceptance direction:** Every variation can be recreated from source crate, seed and versioned parameter set.

### 4. Route Graph and Mix Integrity

Model buses and effects as a directed graph. Detect routing cycles, compute reported latency, preserve sidechain dependency order and make offline rendering deterministic within documented floating-point tolerances.

**Acceptance direction:** A node that exceeds its budget is reported; realtime and offline lanes disclose behavior differences.

### 5. Cohesive Pack and Print QA

Build packs around a declared sonic palette: shared source families, transient character, tonal range, loudness target, loop duration and variation relationships. Check silence, clipping, peak/true-peak, RMS, loudness, DC and mono compatibility.

**Acceptance direction:** Pack cohesion is an inspectable report, not an opaque AI score.

## Versioned contracts to define

- `crategraph.v1` describes source nodes, non-destructive edits, musical events, routes, effect versions and export targets.
- `render-receipt.v1` stores seed, engine revision, source hashes, graph digest, render configuration and output hashes.
- `sample-asset.v1` carries sample rate, channel layout, bit depth, frame count, loop markers, tags and lineage.
- `pack-manifest.v1` links assets to a shared crate, style profile, variant family and QA result.
- `plugin-node.v1` defines parameters, latency declaration, realtime safety and offline-render behavior.

## Verification and quality gates

1. Golden render fixtures: exact comparison for integer paths, tolerance bands for floating-point DSP.
2. Seed replay tests across repeated sessions and process restarts.
3. Route graph tests for cycles, sidechains, latency propagation and disconnected nodes.
4. Audio edge cases: silence, DC offset, denormals, clipped inputs, NaN/Inf, short buffers and extreme sample rates.
5. Chop boundary tests for zero-crossing, fade length, loop seams and resampling modes.
6. Pack tests for asset lineage, manifest completeness and consistent export metadata.
7. Realtime/offline parity tests that report known differences.

## Non-negotiable boundaries

- All audio and DSP implementation lives here; other repositories consume references or exported assets only.
- Third-party samples and plug-ins require rights/provenance metadata; generated output is not automatically rights-cleared.
- Reproducible means within declared engine/platform tolerances, not necessarily bit-identical floating-point output everywhere.

**Cross-repository ownership:** Reaper may provide automation expressions and typed scripting. Pytyliki may supply benchmark evidence for host performance. Neither owns audio DSP or sample formats.

## Visual and product surfaces

The companion SVG is an architectural map for documentation, release notes and review discussion. It is deliberately labeled as a proposal. Before publishing product screenshots or feature claims, replace conceptual elements with captures from a verified build. Keep diagrams accessible, version-controlled and consistent with source contracts.

Recommended follow-on visual set:
- component map showing ownership and data flow;
- state-machine view for the primary lifecycle;
- diagnostic/evidence example with realistic values;
- storyboard for the main desktop/CLI workflow;
- verification map showing which claims are actually covered.

## Delivery sequence

1. Freeze CrateGraph and render-receipt contracts.
2. Ship non-destructive edits and seeded replay for one production path.
3. Add route QA, cohort pack generation and release-ready manifests.

## Release readiness checklist

- [ ] Each proposed feature has an owner and bounded acceptance criterion.
- [ ] Existing canonical contracts and project terminology are reused where possible.
- [ ] No unsupported capability is described as shipped, stable or production-ready.
- [ ] Negative tests cover missing, stale, malformed and ambiguous inputs.
- [ ] The diagram matches the implementation boundary and has accessible text.
- [ ] CI, independent review, rights/licensing and release evidence are checked before public release.
- [ ] The default branch remains unchanged until review and required checks pass.

## Change policy

This atlas is additive. It does not silently replace existing architecture, licenses, API contracts, release workflows or safety policy. If an existing normative document conflicts with a proposal here, resolve the conflict explicitly and update the canonical source first.

---
*Prepared for the VentuSample repository by the Ivan-VHS ecosystem content pass.*

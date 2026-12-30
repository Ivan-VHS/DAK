# VentuSample Function Access Audit v1

**Scope:** Qt desktop generator, 20 first-party plugins, Quantum Audio Engine, Ventu Audio Suite, stochastic router, CineForge and MIDI/preset workflows.

## Current access routes

| Capability | Existing entry point |
|---|---|
| Sample generation | Generator tab: style, target, key/scale, sampler/timbre, BPM/bars/variations/seed, modulation and export |
| Results and diagnostics | Results & Journal tab; output file list and render log |
| MIDI export | File menu |
| Presets | Presets menu: save/load, A/B capture and switch |
| Plugin manager | Plugins menu: discover metadata, enable/disable reviewed plugins and execute attached handlers |
| Quantum Audio Engine — 133 | Plugins menu → Quantum Audio Engine |
| CineForge | Plugins menu → Hollywood Stem Engine |
| Stochastic Router | Plugins menu → Stochastic Routing Meta-Host |
| Ventu Audio Suite — 66 | Plugins menu → dedicated rack |
| First-party plugins | Dynamic entries in Plugins menu, derived from the plugin registry |
| Budget planner | Planning menu |
| Motion preferences | View menu |

## Discoverability gap

The current menu structure provides routes to most shipped subsystems, but a user must know which menu contains each tool. There is no single searchable capability centre that groups the generator, plugin manager, 20 first-party plugins, 133-module Quantum catalogue, 66-effect Audio Suite, stochastic router, CineForge and MIDI/preset operations.

## Required access reconciliation

1. Add a searchable **Ventu Tool Library** as an additional route to existing actions, not a second implementation of the DSP logic.
2. Group entries into Generator, Presets & MIDI, Workspace Plugins (20), Quantum Audio Engine (133), Audio Suite (66), Stochastic Router, CineForge and Utilities.
3. Show source of each number and distinguish stable catalogue identities from unique DSP algorithms: Quantum uses 21 reusable kernels with controlled variants; Audio Suite has 66 descriptors; workspace plugins are a separate subsystem.
4. Each entry should open the existing dialog/handler and show offline/input-format/output-format constraints.
5. Metadata-only discovered manifests stay disabled until a reviewed handler is attached. Do not imply that manifest discovery loads code.
6. Expose the same actions to a searchable command palette and keep menu routes as fallbacks.

## Acceptance

- Every existing plugin, engine, effect, preset and export route appears in the Tool Library and launches its existing implementation.
- Search supports name, category and stable ID.
- Disabled, uninitialized, handler-less and failed plugin states remain distinct and inspectable.
- No VST/AU, real-time device capture, arbitrary DLL/SO loading or network feature is presented as implemented.
- Audio processing remains offline and source files are never overwritten.

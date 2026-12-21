# DAK → HopeYouRise Render Snapshot Bridge v1

**Contract:** `dak.game-hope-you-rise-bridge/v1`  
**Implementation:** C17 user-space library  
**Owner of simulation state:** DAK Game Engine Core  
**Owner of render semantics:** Reaper / HopeYouRise  
**Status:** initial deterministic render-snapshot projection and sanitizer test target added; no GPU provider or renderer is implied.

## Purpose

DAK already owns the authoritative fixed-step game world, its Q16.16 simulation state, generation-safe entities and input/event queues. HopeYouRise must not create a second simulation ECS or mutate DAK's world. This bridge exposes a read-only, render-facing structure-of-arrays projection that Reaper can validate and convert into API-neutral render intent.

The first vertical slice deliberately exports only entities that have both Transform and Sprite components. Other visual kinds (tilemap, vector, mesh and Gaussian splat) will be admitted by future versioned resource/component adapters; they are not fabricated from a sprite record.

## Ownership and data flow

```text
DAK C17 world
  - authoritative fixed-step tick
  - Q16.16 transform state
  - generation-qualified entity slots
  - opaque asset identities
          |
          | dak_game_world_build_hyr_snapshot()
          v
DAK → HopeYouRise bridge
  - stable slot order
  - entity + slot generation
  - parallel render columns
  - caller-owned buffers
          |
          | versioned snapshot
          v
Reaper / HopeYouRise
  - validate world/resource generations
  - camera, projection and render ordering
  - build API-neutral RenderIR
          |
          v
qualified DAK host + Pytyliki provider
  - capability checks
  - device/driver generation checks
  - future GPU submission and presentation
```

The bridge has no file access, allocation, thread, window, GPU, DMA or device side effects. The snapshot is descriptive data, not permission to access a resource or submit a command.

## C ABI

Header: `include/dak/game/hope_you_rise_bridge.h`  
Implementation: `src/game_hope_you_rise_bridge.c`  
Library: `dak_game_hope_you_rise_bridge`

`DakGameHyrSnapshot` carries:
- ABI major/minor and source world generation;
- count and caller-provided capacity;
- parallel columns for entity slot/generation, transform, resource ID, material ID, visual kind, ARGB tint and render layer.

`DakGameHyrEntity` combines slot index with slot generation. The snapshot's `source_world_generation` qualifies the whole batch. A stale slot or world generation can therefore be rejected before the render layer resolves any resource.

Transforms are copied in their original DAK Q16.16 representation. This bridge performs no floating-point conversion. Material ID zero denotes the renderer's selected default material; resource IDs remain opaque identities and are never treated as pointers or access grants.

The output is sorted by ascending simulation slot index. This is a stable deterministic order independent of input/event queue contents. An entity is emitted only if it is active and both Transform and Sprite bits are present.

## Capacity and atomicity

All output storage is caller-owned. For a non-empty scene, all seven output arrays must be present, correctly aligned, sized to the declared capacity and pairwise disjoint. They must not overlap the source world, source entity/input/event storage or the snapshot descriptor.

The bridge performs a complete validation/counting pass before writing any output column.

- If the capacity is too small, it sets the source generation and required count, returns `DAK_GAME_BUFFER_TOO_SMALL`, and leaves every output array byte-for-byte untouched.
- If the world or descriptor is malformed, the bridge returns a stable DAK status and performs no output-column write.
- An empty renderable world succeeds with zero count and may use null output pointers and zero capacity.
- The source world and its simulation digest are not modified by snapshot construction.

The host must still ensure that every caller-owned array really contains the declared capacity. Portable C cannot discover an allocation's actual extent from a raw pointer.

## Verification

The dedicated test target is `dak_game_hope_you_rise_bridge_tests`; the CTest is `dak-game-hope-you-rise-bridge`.

Tests cover:
- stable entity ordering and correct generation-qualified identities;
- Q16.16 transform, opaque asset ID, default material, visual kind, tint and layer projection;
- exclusion of entities without a Sprite component;
- no simulation-state mutation (before/after world digest comparison);
- undersized-buffer required count and absence of partial writes;
- zero-entity snapshots without output storage;
- ABI mismatch, corrupted component flags and overlapping output columns.

Run the focused native test:

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_hope_you_rise_bridge_tests --parallel
ctest --test-dir build --output-on-failure -R "^dak-game-hope-you-rise-bridge$"
```

The DAK game-engine workflow builds this target under AddressSanitizer and UndefinedBehaviorSanitizer.

## Explicit limits

This is a data bridge, not a finished renderer. It does not:
- create or own an ECS, alter simulation tick state or interpolate game logic;
- load asset bytes, decode KTX2/Basis, meshopt or Gaussian splats;
- create GPU textures, buffers, shaders, pipelines, command queues or swapchains;
- choose a camera, cull geometry, sort transparent primitives or draw pixels;
- grant resource, filesystem, process or device permissions.

The next renderer-side stage is a Reaper/HopeYouRise RenderIR consumer and CPU/reference renderer. A real WebGPU/native provider comes after the reference path and requires target-specific device, validation-layer and frame-capture evidence.

## Related work

- [HopeYouRise core and roadmap](https://github.com/Ivan-VHS/Reaper/pull/892)
- [Pytyliki native validation boundary](https://github.com/Ivan-VHS/Pytyliki/pull/607)
- [DAK game runtime services](https://github.com/Ivan-VHS/DAK/pull/410)

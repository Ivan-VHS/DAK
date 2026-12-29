# Pytyliki Physics 2D Broad Phase v1

A bounded C11 leaf library for deterministic 2D AABB candidate generation.

## Contract

- Public header: `<pytyliki/physics2d.h>`
- CMake target: `pytyliki_physics2d`
- ABI version: `PL_PHYSICS2D_ABI_VERSION = 1`
- Maximum input bodies: 256
- Coordinate representation: signed Q16.16 integers
- Storage: caller-owned input and output arrays; no allocation, locks or hidden state
- Output: stable pairs ordered by ascending input entity ID
- Bounds: half-open rectangles; edge-touching is not an overlap
- Filtering: symmetric layer/mask comparison

The function validates the entire input and counts pairs before writing. A caller can query the required output capacity with a null output pointer and zero capacity. An undersized buffer returns the required count and leaves the output untouched.

## Explicit scope boundary

This module implements broad-phase AABB overlap only. It does not implement narrow-phase contact manifolds, rigid-body integration, impulses, friction, joints, constraints, continuous collision detection, spatial trees, ECS ownership or multithreaded scheduling. DAK remains the owner of game-world semantics; Pytyliki owns this bounded numeric kernel.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DPYTYLIKI_ENABLE_SANITIZERS=ON
cmake --build build --target pytyliki-physics2d-tests --parallel
ctest --test-dir build -R physics2d-aabb-broadphase-v1 --output-on-failure
```

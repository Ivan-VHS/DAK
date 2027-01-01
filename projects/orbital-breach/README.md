# ORBITAL BREACH

**A one-button orbital bullet-hell / extraction arcade.** A standalone C# game project inside DAK. It does not depend on Potreby, the DAK fighting-game content, or another game module.

## Play

- **Draft:** configure all eight orbit cells. Each cell gets one of three actions: **A** Pulse Lance, **K** Tether / Boost, or **G** Phase Shield.
- **Flight:** one action button only — **Space** or **Left Mouse Button**. Tap to activate the current cell. Hold to overload K/G; overload creates heat. Time a tap as a projectile closes to parry it.
- **Objective:** collect cargo with K, carry it through the open extraction gate, and deliver at least two containers before the eight-cell sector ends.
- **Never coast:** angular momentum decays. Falling below the minimum orbit speed starts Gravity Drag: the orbit collapses and hull damage rises.
- **Replay:** the seed, plan and fixed-tick input stream are recorded to a bounded replay buffer and can be saved as `OBR1`.

## Build

Requires the .NET 10 SDK. The renderer uses [Raylib-cs 8.1.0](https://www.nuget.org/packages/Raylib-cs/8.1.0).

```sh
dotnet restore OrbitalBreach.csproj
dotnet run --project OrbitalBreach.csproj -c Release
```

Run the isolated headless core checks without opening a window:

```sh
dotnet run --project tests/OrbitalBreach.Core.Tests.csproj -c Release
```

The game has no external art or audio assets. Its scene, particles, audio pulses and encounter layout are generated from the sector seed. Audio is synthesized at runtime.

## Controls

| Context | Input |
|---|---|
| Draft | Click A / K / G in each of the eight cells |
| Launch | Click **LAUNCH SECTOR** or press Enter |
| Flight | Hold Space or the left mouse button — the only gameplay control |
| Results | Enter to return to the draft |

The seed is displayed during flight and is reproducible. Each replay stores the initial seed, packed eight-cell plan, and fixed-tick button edges/held states.

## Responsive presentation

The draft grid is centered and width-capped on wide displays. Card geometry is shared by drawing and pointer hit-testing, so clickable regions stay aligned when the window is resized. The minimum supported desktop window remains 1024×720; high-DPI screenshot regression is still a release gate.

## Project boundaries

`Core/` owns deterministic simulation, rules, seeded RNG and replay serialization. It contains no Raylib references and no per-tick heap allocations. `Render/` is a replaceable 2D presentation layer. `Audio/` generates short synthesized tones through Raylib's audio stream. `tests/` exercises the core without opening a window.

This project is intentionally isolated at `projects/orbital-breach/`. It does not alter the shared DAK game engine, Potreby, other game projects, root CMake targets or existing workflows.

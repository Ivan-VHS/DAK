# ENTROPY RELAY

**A one-button entropy-survival game in five connected phases.**

ENTROPY RELAY is an independent C# game project. It has its own runtime, save data, deterministic world seed, phase controllers and tests. It does not reference, import, or share gameplay code with any other DAK game.

## The five phases

1. **PULSE** — read the fog's rhythm and spend well-timed impulses to build energy.
2. **ORBIT** — hold to form a gravity anchor, then release to slingshot toward the gateway.
3. **GARDEN** — switch the 8×8 cellular archive between growth and decay until its key pattern stabilizes.
4. **SIGNAL** — boost the carrier while it is weak, then release to clear noise and maintain correlation.
5. **MEMORY** — scan a decaying 8×8 archive, recover five fragments and preserve them across cycles.

The same physical control changes meaning with the current phase. World generation is derived from one ulong seed. A seed can be replayed for deterministic debugging:

~~~sh
dotnet run --project EntropyRelay.csproj -- --seed 123456
~~~

## Requirements

- .NET 9 SDK
- No NuGet packages
- No external assets

## Run

~~~sh
dotnet run --project EntropyRelay.csproj
~~~

On Windows, the console input adapter reads native key-down and key-up events. Hold **Space** to maintain a gravity anchor or boost a transmission; release it to trigger the phase action. On terminals that do not expose key-release events, Space is treated as an impulse tap. Press **Esc** to exit; progress is saved automatically.

Use --silent to disable generated tones:

~~~sh
dotnet run --project EntropyRelay.csproj -- --silent
~~~

## Validate

~~~sh
dotnet run --project EntropyRelay.csproj -- --self-test
~~~

The self-test path exercises seed determinism, pulse bounds, the cellular automaton, signal stability and memory-grid safety without starting the interactive host.

## Persistence

The narrative log is stored outside the repository:

- Windows: %LOCALAPPDATA%/IvanVHS/EntropyRelay/save.json
- Linux/macOS: $XDG_DATA_HOME/IvanVHS/EntropyRelay/save.json, or ~/.local/share/IvanVHS/EntropyRelay/save.json

Writes use a temporary file followed by an atomic replacement. A save failure does not interrupt an active run.

## Project boundary

Everything required to build and run this game lives under projects/entropy-relay/. No global DAK launcher, catalog, shared game contracts, or other game's files are modified by this standalone drop.

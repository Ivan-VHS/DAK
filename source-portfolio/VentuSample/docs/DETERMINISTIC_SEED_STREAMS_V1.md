# Deterministic random streams v1

**Status:** implemented in the offline generator; manifest seed records are versioned as `vhs-domain-mix32-mt19937-v1`.

A single random engine couples unrelated parts of a render: adding a noise draw can change later note choices or timing. VentuSample now derives independent streams from the master seed, zero-based variation index and a stable domain tag.

## Domains

| Domain | Tag | Purpose |
|---|---:|---|
| `pattern` | `0xA341316C` | Stochastic hit and pattern decisions |
| `pitch` | `0xC8013EA4` | Note degrees, octave choices and randomized percussive pitch |
| `envelope` | `0xAD90777D` | Note duration and randomized event levels |
| `noise` | `0x7E95761E` | Drum noise, grit and transient noise |
| `modulation` | `0x9E3779B9` | Pan and pitch-glide variation |
| `jitter` | `0xD1B54A35` | Microtiming, step offsets and vinyl-dust positions |

The tags are part of the v1 compatibility contract. Do not change a tag or domain assignment without incrementing the derivation version.

## Seed derivation

All inputs are reduced to unsigned 32-bit values. The generator first combines the master seed, variation and domain:

```text
value = master_seed
      XOR ((variation + 1) * 0x9E3779B9)
      XOR domain_tag
```

The value then passes through a fixed 32-bit avalanche mix:

```text
value += 0x9E3779B9
value = (value XOR (value >> 16)) * 0x85EBCA6B
value = (value XOR (value >> 13)) * 0xC2B2AE35
stream_seed = value XOR (value >> 16)
```

All arithmetic is unsigned modulo (2^{32}). The public `deriveSeed` function exposes this contract to tools and tests.

Each domain seeds its own `std::mt19937`. Random real values are mapped from the engine's 32-bit output using a fixed (2^{-32}) scale. Integer ranges use rejection sampling before modulo reduction, avoiding bias and avoiding implementation-specific `std::uniform_*_distribution` mappings.

## Manifest

Each generated file record includes a `seed_streams` object:

```json
{
  "seed_streams": {
    "algorithm": "vhs-domain-mix32-mt19937-v1",
    "pattern": 123,
    "pitch": 456,
    "envelope": 789,
    "noise": 101,
    "modulation": 202,
    "jitter": 303
  }
}
```

The numbers above are illustrative. A real manifest stores the actual derived 32-bit seeds for that file's variation. The root parameter record continues to store the master seed.

## Isolation guarantees and limits

- Drawing more values from one domain does not advance any other domain's engine.
- Changes to noise synthesis cannot consume pitch, pattern or timing values.
- Changes to pitch selection cannot consume the envelope or modulation stream.
- The same master seed, variation and domain always produce the same stream seed.
- A changed domain tag or mapping algorithm requires a new version string and new golden fixtures.

This is not a promise that floating-point audio renders are bit-identical across every CPU, compiler and math library. Trigonometric and floating-point implementations can vary. It makes seed derivation and the underlying integer random streams explicit and stable, and keeps same-build render determinism testable.

## Migration

This changes the generator's random sequence from the earlier single-engine implementation. Existing packs remain valid, but rerendering an old parameter set with the new generator version may produce different audio. Keep the generator revision and manifest with every published pack.

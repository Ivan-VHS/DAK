# CHRONO-SYNAPSE native core v1

**Contract:** `pytyliki.chrono-synapse-native.v1`  
**Native ABI:** `chrono_synapse.h`  
**Implementation:** C17, bounded fixed-point arithmetic  
**Reference:** Reaper `.rpr` source and canonical conformance vector  
**Status:** source and CTest target added; CI execution, platform profiling and DAK linkage pending.

## Ownership

Pytyliki owns deterministic transforms only. It does not open platform sensors, install input hooks, read system clocks, own sockets, persist data, render UI, issue haptic effects or control an audio device. DAK gathers explicitly consented, content-free features and supplies a validated packet. Reaper owns admission policy and graph semantics. VentuSample owns the future audio handoff boundary.

## Build

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target pytyliki-chrono-synapse-tests
ctest --test-dir build --output-on-failure -R chrono-synapse-c17-fixed-point-contract
```

The library target is `pytyliki_chrono_synapse`; its source compiles as C17 even though the repository compatibility aggregate remains C11. The public C API is in `src/chrono_synapse.h`.

## Numeric contract

- Timestamp: monotonic microseconds; accepted range is positive and no greater than signed 64-bit max.
- Period: 1,000 through 2,000,000 microseconds; non-monotonic and out-of-range packets are rejected.
- Cadence: millihertz, 0 through 240,000.
- Entropy and weight: unsigned Q15, 0 through 32,768.
- EMA: alpha 4,588 / 32,768 with floor division for negative deltas, matching Reaper integer semantics.
- Weight: inverse smoothstep with normalized thresholds 0.05 and 0.95.
- Swing: fractional cadence multiplied by the 0.618034 approximation, mapped into 0 through 12,500 microseconds.
- Node and cluster grouping values: FNV-1a 32-bit hashes over explicit little-endian period bytes, with different field order for node and cluster; never identity or security tokens.
- Desktop/mobile fusion: 65/35 Q15 weighting, strict 1,800 microsecond phase threshold, 1.25 gain only when phase-locked, Q15 clamp, XOR node IDs and OR cluster masks.

All intermediate products use bounded 64-bit integer arithmetic. The transform functions have no heap allocation, global mutable state, I/O, locks, sleeping, network, sensor calls or audio calls. State changes and output publication happen only after input validation succeeds.

## Canonical vector

This input is present in both `robotics/chrono_synapse_core_tests.rpr` and `tests/test_chrono_synapse.c`:

| Field | Value |
|---|---:|
| Previous timestamp | 2,000,000 µs |
| Previous EMA entropy | 8,192 |
| Packet timestamp | 2,500,000 µs |
| Cadence | 93,000 mHz |
| Entropy sample | 8,192 Q15 |
| Device mask | 1 (desktop) |
| Expected node ID | 29,449,272 |
| Expected weight | 28,632 Q15 |
| Expected swing offset | 5,964 µs |
| Expected cluster hash | 891,290,364 |

The C17 test and Reaper reference assert exact equality for every output field. That vector is an initial parity anchor; it is not yet a full generated corpus or proof of target-specific performance.

## Safety and release gates

The library receives already-reduced numeric metadata. The input contract forbids key codes, typed text, clipboard contents, screen content, raw pointer coordinates, location, contact lists and microphone data. Hash values are non-cryptographic grouping hints only.

The C17 source has not yet been built on the repository CI runner in this change. No allocator/latency benchmark, Android/Windows integration, secure peer transport, graph renderer, live audio/haptic path or signed product binary is claimed. Release acceptance requires passing C17 and Reaper parity tests, DAK integration tests, sanitizer runs and per-target performance evidence.
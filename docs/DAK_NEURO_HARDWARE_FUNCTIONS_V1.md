# DAK Neuro Hardware Functions v1

**Canonical policy language:** Reaper  
**Native implementation:** DAK C17 user-space library  
**Machine-readable catalogue:** `catalogs/neuro-hardware-functions.v1.json`  
**Schema:** `schemas/neuro-hardware-functions.v1.schema.json`  
**Status:** bounded Reaper reference functions and a host-native C17 arithmetic library; hardware effects remain gated.

## Architecture

```text
Caller-supplied telemetry / descriptors
                |
                v
      Reaper neuro_hardware.rpr
      deterministic neural policies
                |
        versioned function contract
                |
                v
     DAK C17 neuro-hardware ABI
     pure arithmetic + trace cursor
                |
                v
   Pytyliki / OPlague provider evidence
     read-only, source-labelled inputs
```

Reaper remains the semantic owner. DAK's C17 library mirrors the bounded scalar and trace operations for native host consumers. Neither layer may grant capabilities. Python tooling validates the catalogue and compatibility declarations; it does not infer measurements.

## Delivered function families

| Function | Purpose | Native status |
|---|---|---|
| Reverse trace / system debugger | Move through saved diagnostic snapshots in either direction | C17 cursor implementation |
| Cold difference | Compare current measurement with a baseline using a noise deadband | C17 |
| Cloud power planner | Evaluate bounded integer powers and mark an explicitly opted-in job as remotely eligible | C17 planner; no network transport |
| Copper thermal estimator | Calculate conduction-path thermal resistance and estimated temperature rise | C17 |
| PCB load analyzer | Calculate (I^2R) trace heating and compare a measured/specified current with a rated current | C17 |
| Peripheral power summator | Add loads on one identified rail and report headroom/over-budget state | C17 |
| Boost headroom | Combine thermal, power and scheduler headroom into a 0–1 recommendation | C17 |
| Hardware equality | Compare required hardware-feature masks with available features | C17 |
| System equality | Compare ABI major, ISA, pointer width, endianness and calling convention | C17 |
| Function summator | Kahan-compensated weighted aggregation | C17 |
| Monopoly summator | Herfindahl-Hirschman provider concentration index | C17 |
| Neural model score | Invoke the existing Reaper dense-model inference with a caller-supplied validated model | Reaper reference only |

## Mapping of the requested concepts

- **«Обратный ход процессора»** is implemented as reversible navigation through recorded trace frames, not as physical reversal of CPU instructions or side effects.
- **«Холодный вычет разниц»** is a baseline delta with a configurable deadband.
- **«Облачный обсчёт степеней»** is bounded exponentiation plus an explicit remote-eligibility descriptor. No network request or remote compute is performed.
- **Copper cooling** is represented as a conduction-path thermal estimator (R_{th}=L/(kA)). It does not install a copper heat spreader or control cooling.
- **PCB load analysis** computes (I^2R) heating from supplied current and resistance. It cannot certify trace width, copper weight, via thermal behavior, solder mask, enclosure airflow or safe board temperature without calibrated design data.
- **Peripheral power aggregation** is confined to a single supply rail. A GPU PCIe bus cannot safely be "boosted" by transferring RAM rail power through thyristors. This package intentionally does not implement cross-rail current injection, overclocking or voltage manipulation.
- **Boost outside trap** is a bounded headroom recommendation; applying clocks, voltage, TDP or fan curves requires a separately reviewed hardware provider and must remain under thermal/electrical safety limits.
- **Hardware equality** means capability-set compatibility, not identical silicon.
- **System equality** means ABI/platform-contract compatibility, not identical operating systems.
- **System debugger / reverse stepping** replays recorded snapshots and does not attach to a running privileged kernel.

## Bounds and evidence

The catalogue fixes the function count, domains, effects and numeric bounds. Reaper's conformance fixture validates reference-runtime behavior. DAK's CTest suite validates the C17 ABI. Neither test proves physical thermal, PCB or PSU behavior: those require actual instruments, calibrated sensors, hardware-specific parameters and independent review.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python tools/validate_neuro_hardware_catalog.py
python -m unittest tests.test_neuro_hardware_catalog -v
```

The new target is `dak_neuro_hardware`; the test is `dak-neuro-hardware-contracts`. Reaper source verification is maintained in the Reaper repository's feature branch until its CI run completes.

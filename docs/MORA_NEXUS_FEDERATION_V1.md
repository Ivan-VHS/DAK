# Mora Nexus — Unified Project Fabric v1

Mora Nexus is the repository-backed system map inside the native Blackline/Mora desktop. It makes the portfolio visible as one coherent workspace without pretending that separately owned products have become one process or one release.

## What it provides

- A versioned manifest at ecosystem/nexus.v1.json describing each project, its owner, responsibility, maturity and display position.
- A native Qt page in Blackline/Mora with a relationship graph, project cards and direct repository links.
- Explicit relationship states: integrated adapter, optional, read-only, documented and host-adapter-required.
- A deterministic validator and regression tests for duplicate identities, unknown endpoints, duplicate graph positions and unsupported states.

## Ownership map

| Project | Authoritative responsibility |
|---|---|
| DAK | OS, kernel, DABI64, services, policy and Mora shell |
| Reaper | Programming language and toolchain |
| Pytyliki | Native host inspection and bounded measurements |
| OPlague | Device and driver evidence |
| VentuSample | Audio production and offline DSP |
| SAM | Safe repository delivery and auto-merge orchestration |
| DIND | AI media-production work orders |
| Potreby | Native fighting-game product |
| Kaskad | Mathematical research corpus |
| Kungen | Karate learning and reference library |

The graph deliberately leaves standalone peers visible without drawing fictitious runtime links. DAK ↔ Reaper, DAK ↔ Pytyliki, DAK ↔ OPlague, DAK ↔ VentuSample, DAK ↔ Potreby, SAM ↔ Reaper and DIND ↔ Reaper/VentuSample are each labelled with the boundary described in the source repositories.

## Build and inspect

The page is part of the existing native desktop target:

~~~sh
cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target dak-desktop --parallel
ctest --test-dir build/dak-desktop-native --output-on-failure -R native-desktop-smoke
~~~

In Blackline, open NEXUS / СВЯЗИ from the left navigation or the dock. The graph and project list are loaded from the manifest at runtime; the app does not need a web server.

Validate the data contract independently:

~~~sh
python tools/validate_nexus.py
python -m unittest discover -s tests -p test_nexus_manifest.py -v
~~~

## Status semantics

The project maturity field is inventory metadata: core, active or standalone. It is not a health check.

Connection states have narrow meanings:

- integrated_adapter — the DAK native build includes the named adapter.
- optional — an explicitly selected optional interface or asset handoff exists.
- read_only — exchanged data is evidence only; no privileged mutation is implied.
- documented — a repository boundary or integration profile is documented, not a running service.
- host_adapter — execution requires a separately configured host adapter and explicit approval.

The UI labels the view as a manifest-backed architecture map. It does not show synthetic online status, live CPU telemetry, driver health or release readiness.

## Safety and evolution

Repositories retain separate source ownership, tests, releases and security boundaries. Cross-project work uses versioned contracts and explicit adapters. A new connection must include its endpoints, contract, state and a short statement of the exact boundary; unknown state is rejected by the validator.

# DAK Occult Semantic Runtime

Every unique supplied term is registered as a stable DAK symbol and an individually callable Reaper function. This is a system semantic layer and command router, not a glossary/atlas application.

## Components
- `occult.rpr`: per-term exported `craft` handlers plus the Reaper resolver/dispatcher.
- `manifest.v1.json`: user-space service identity and zero-capability policy.
- `../include/dak/occult/runtime.h` + `../src/occult_runtime.c`: native C11 symbol dispatcher.
- `../catalogs/occult-runtime.v1.json`: versioned machine-readable symbol registry.
- `../tests/test_occult_runtime.c`: native host conformance tests.

## Reaper calls
```reaper
import "occult.rpr" as occult
make item := occult["occult_dispatch"]("сатана", [])
make fn := occult["occ_0002_satana"]([])
emit item
emit fn
```

## Native build
```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_occult_runtime_tests --parallel
ctest --test-dir build -R dak-occult-runtime --output-on-failure
```

The native library is linked by both `dak_reaper_system_abi` and `dak_system_runtime`, making the semantic dispatcher available to the OS-owned Reaper/system runtime integration boundary. The C API resolves exact lower-case UTF-8 terms. The Reaper reference runtime performs case normalization before calling its local symbol registry.

No kernel or DABI64 syscall is introduced. The C11 service is a deterministic user-space policy core that returns a typed semantic dispatch result and never performs a host action.

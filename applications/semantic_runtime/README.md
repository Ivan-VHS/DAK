# DAK Semantic Domains Runtime v2

This is a programmer-semantic runtime, not an atlas or a supernatural/ritual subsystem.

## Contract
- 487 stable symbols, each with an individual Reaper `craft` function.
- 35 active operation families across runtime, compiler, memory, scheduler, resources, streaming, events, IPC, security, storage, tests, observability, policy and data.
- Every symbol has a stable ID, domain, operation, result type and Russian programmer interpretation.
- Reaper's lexer and grammar remain unchanged: symbols are explicit runtime calls.
- C11 returns deterministic typed operation plans; no implicit host action is performed.

## Reaper
```reaper
import "semantic.rpr" as sem

make root := sem["semantic_dispatch"]("люцифер", [])
make stream := sem["semantic_dispatch"]("левиафан", [9, 10])
make budget := sem["semantic_dispatch"]("маммона", [40, 100])
make tx := sem["semantic_dispatch"]("чёрная месса", [17, 18])

emit root
emit stream
emit budget
emit tx
```

## Native API
`include/dak/semantic/runtime.h` exposes the immutable symbol table, exact UTF-8 lookup, catalogue validation and `dak_semantic_dispatch`. The C API takes a symbol ID and two bounded numeric operands, returning a typed plan/status. Host operations require separate adapters and explicit capabilities; this library never performs them.

## Build
```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_semantic_runtime_tests --parallel
ctest --test-dir build -R "^dak-semantic-runtime$" --output-on-failure
```

Complete word-by-word mappings are in `catalogs/semantic-runtime.v2.json`.

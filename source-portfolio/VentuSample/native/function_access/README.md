# Native C Function Access core

Build with `cmake -S native/function_access -B build/function-access`, `cmake --build build/function-access --config Release`, then `ctest --test-dir build/function-access --output-on-failure`.

The CLI supports `list`, `search <text>`, `show <id>` and `check`. Status distinguishes C-native code from current non-C hosts and planned work. This is an inventory and navigation primitive, not a fake action backend. Existing GUI and services are not yet ported merely because this registry is compiled as C.

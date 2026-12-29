# Native C Function Access core

Build with `cmake -S native/function_access -B build/function-access`, `cmake --build build/function-access --config Release`, then `ctest --test-dir build/function-access --output-on-failure`.

The CLI supports `list`, `search <text>`, `show <id>` and `check`. Status distinguishes C-native code from current non-C hosts and planned work. This is an inventory and navigation primitive, not a fake action backend. Existing GUI and services are not yet ported merely because this registry is compiled as C.

## Windows native GUI

The optional `function_access_gui` target is a native Win32 view over the same C11 registry. It presents named Search / Matches / Route-Maturity-Boundary zones, uses 44–48 logical-pixel input/action targets, and supports `Ctrl+F` (focus search), `Escape` (clear search), `F5` and `Ctrl+Enter` (run the selected action). The Run control stays disabled unless `fa_registry_action_available` accepts the selected ID. This GUI does not change the registry's capability boundary.

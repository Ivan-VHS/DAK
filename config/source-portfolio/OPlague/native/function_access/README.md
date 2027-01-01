# OPlague native C Function Access

Build: `cmake -S native/function_access -B build/function-access`, `cmake --build build/function-access --config Release`, `ctest --test-dir build/function-access --output-on-failure`.

Run `function_access list`, `function_access search <text>`, `function_access show <id>` or `function_access check`.

This C11 registry exposes real routes and maturity. It is not a device-inspection backend and does not authorize driver install/load, package extraction, device mutation or security verdicts. Existing Python host features remain marked host-only until ported to C.

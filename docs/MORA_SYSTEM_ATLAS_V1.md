# Mora System Atlas v1

**Surface:** Mora native desktop → System  
**Implementation:** desktop-native/src/system_atlas.cpp  
**Evidence sources:**

- .architecture/repository-systems.v1.json
- .architecture/module-boundaries.v1.json
- federation/repositories.v4.json

## Purpose

System Atlas gives Mora one visible composition view for the operating-system layers and the federated source portfolio. It turns architecture manifests that were previously inspected separately into a single, refreshable native surface.

The view has four parts:

1. **System composition** — the six canonical DAK system groups from the versioned repository-systems registry, displayed in dependency order.
2. **Evidence coverage** — the number of declared evidence paths currently present inside the inspected DAK checkout.
3. **Source portfolio** — the federated peer repositories and whether their declared source snapshot directories are materialized locally.
4. **Boundary rules** — declared dependency direction and forbidden dependency edges, shown as architecture guardrails.

## Truth and trust rules

- This is a read-only inventory of local files and versioned manifests.
- partial, implemented and other maturity values are displayed exactly as declared by the registry; the UI does not promote maturity because a path exists.
- File presence is not a passing test, successful build, native boot, running kernel service, driver activation or runtime integration.
- A peer snapshot is never built or executed by the Atlas.
- Paths must be relative to the package root. Parent traversal and paths resolving outside the root are rejected.
- The report is copied to the clipboard only after an explicit user action.
- A missing or malformed mandatory manifest produces a visible error instead of a fabricated healthy state.

## Build and test

The native desktop CMake project builds dak-system-atlas-tests and registers the native-system-atlas-inventory CTest.

From the repository root:

~~~sh
cmake -S desktop-native -B build/system-atlas -DBUILD_TESTING=ON
cmake --build build/system-atlas --target dak-system-atlas-tests
ctest --test-dir build/system-atlas -R native-system-atlas-inventory --output-on-failure
~~~

Run the desktop smoke test with dak-desktop --smoke-test --root PATH-TO-DAK-CHECKOUT to verify that the integrated native shell can construct its pages without requiring a visible display.

## Scope

System Atlas v1 does not start services, install packages, alter configuration, grant capabilities, load drivers or claim that the running host is booted into DAK. It is the composition map and evidence lens for the product; runtime health providers can be attached later through their own versioned contracts.

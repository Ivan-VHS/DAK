# System Atlas v1

System Atlas is the shared architecture overview for the DAK repository and the Mora desktop shell.

## What it joins

- Architecture layers from .architecture/module-boundaries.v1.json.
- OS capability maturity from .architecture/repository-systems.v1.json.
- Cross-project ownership from .architecture/monolith-registry.v1.json.
- Explicit peer integration boundaries from .architecture/monolith-binding.v1.json.

The generated artifact is control-center/system-atlas.v1.json. It is consumed by the native Mora System Atlas page and the optional Control Center browser preview. The static catalogue remains the component-level source index; Atlas adds architectural relationships and ownership instead of duplicating that catalogue.

## Generate and validate

~~~sh
python tools/build_system_atlas.py
python tools/build_system_atlas.py --check
python -m unittest discover -s tests -p "test_system_atlas.py" -v
~~~

The generator uses only the Python standard library. It writes deterministic JSON without a generation timestamp. CI checks that the committed snapshot matches all four canonical inputs.

## Reading the status

- System maturity is copied verbatim from the system registry.
- Layer status describes the declared architecture boundary, not runtime completion.
- Allowed and forbidden dependencies are contract declarations, not an observed build/link graph.
- Portfolio ownership documents domain responsibility. It does not imply that peer source code is compiled or linked into DAK.
- Atlas does not display live CI, process, kernel, hardware, or telemetry state.

A specification, inventory or generated card does not make a capability production-ready. Raise maturity only after focused implementation and conformance evidence exist.

## Mora integration

The native Qt shell exposes Atlas as its own System Atlas page and Dock shortcut. It reads the committed snapshot locally; it does not use WebView, a local HTTP server, or network calls. The browser preview reads the same JSON artifact and is a visual companion, not the native desktop runtime.

The page is read-only. It helps locate module boundaries, evidence paths and project ownership without moving code, changing privileges, or modifying external repositories.

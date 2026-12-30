# Three-layer framework expansion

OPlague now has a reusable planning layer for its existing declarative plugin catalog: contract validation, dependency-first composition, and runtime health evidence. `from_plugin_specs()` adapts the built-in `PluginSpec` records without loading third-party code. The planner is deliberately non-executing; the existing read-only plugin manager remains the dispatch boundary.

Run `python -m unittest tests.test_framework_scale -v` from the repository root.

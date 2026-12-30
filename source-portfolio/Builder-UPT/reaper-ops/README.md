# Builder-UPT Reaper build planner

`build_graph.rpr` validates declared build-step dependencies, resolves a deterministic dependency-first order and checks artifact receipts against an explicit target and digest.

The planner does not run shell commands, download toolchains, write executables, sign packages or claim a completed build. Execution remains a separately configured and permissioned build host responsibility.

Run from the release root after installing Reaper:

```sh
python -m reaper --check reaper-ops/build_graph.rpr
python -m reaper reaper-ops/test_build_graph.rpr
```

The source distribution does not bundle the Reaper interpreter. Reaper execution was not available in the reconstruction environment; the `.rpr` sources are preserved and the Python planner implementation is covered by the included test suite.

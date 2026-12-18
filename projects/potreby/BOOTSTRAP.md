# Potreby source bundle — import and build

The complete v0.3.0 source snapshot is supplied as the `Potreby_0.3.0_source.zip` attachment and archived in ChatGPT Library at `/Potreby/Source 0.3.0`.

The archive contains the source tree at its root. From the DAK repository root, place the archive there and run:

```sh
unzip Potreby_0.3.0_source.zip -d projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

The repository branch currently carries the project identity, content manifests, Duck/Mora registry integration and status/roadmap documents. The ZIP is the complete 28-file source snapshot; it has not yet been mirrored as individual source files in the Git tree. Import it before attempting a local build.

The current native host is Linux/X11. The Reaper 60 Hz combat core and acceptance tests are in the source bundle but require the Reaper runtime and are not yet connected to native renderer/input. No compiled binary is bundled. Mora's QProcess launcher remains user-initiated and resolves only to a path within the Potreby package.

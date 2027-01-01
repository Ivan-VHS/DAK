# Potreby 0.4.0 build entry point

The repository root is the single supported CMake entry point. The v0.4.0 native procedural fighting game is included as the only default product target.

```sh
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/potreby
```

The binary is written to `build/bin/potreby`; generated files are never written into the source tree. Interactive play requires an X11 session. The CLI and deterministic combat tests are headless.

The source checkout can read the 14-entry portrait atlas and its index in `assets/fighters/`. Portable packages do not bundle historical artwork pending an individual redistribution-rights audit and use a monogram fallback.

Reaper source/tests and DAK integration contracts remain preserved engineering materials, not part of this native host build.

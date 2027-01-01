# First steps

Pytyliki is a local processor-systems workstation. Start with observation, keep workloads bounded and treat every result as evidence about the machine and run that produced it.

This guide is for a first build and a first diagnostic session. It does not grant additional hardware permissions or change the safety contract.

## 1. Check the build environment

Required tools:

- CMake 3.16 or newer.
- A C11 compiler: MSVC, GCC or Clang.
- Git.

The repository CI builds and tests the C11 core/CLI on Ubuntu and Windows. The Win32 desktop application is Windows-only. ARM64 and other CPU/OS combinations are not claimed as verified unless their own build and test evidence exists.

## 2. Configure, build and test

### Linux

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

### Windows (MSVC)

~~~powershell
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
~~~

With Visual Studio or another multi-configuration generator, executables are under `build/Release`. With a single-configuration generator, they are under `build`.

## 3. Run a first profile

### Linux

~~~sh
./build/pytyliki --profile
./build/pytyliki --suite --repeat 3
~~~

### Windows (MSVC, Visual Studio generator)

~~~powershell
.\build\Release\pytyliki.exe --profile
.\build\Release\pytyliki.exe --suite --repeat 3
~~~

The profile reports the detected processor identity, logical topology, memory and ISA flags. AVX-family usability includes the operating system's extended-state support; capability reporting does not itself execute SIMD instructions.

The suite reports per-run checksums and integrity status. With three repetitions, one pass is a warm-up and three passes are reported as measured runs.

For an explicit, reversible placement test, first inspect the allowed processor list and then pin the benchmark thread to one listed CPU:

```sh
./build/pytyliki-workbench-cli --profile --json
./build/pytyliki-workbench-cli --suite --repeat 3 --affinity-group <current_group> --affinity-cpu <allowed_processor> --json
```

The report records the selected group/CPU and confirms that the prior thread affinity was restored. The option affects only the calling benchmark thread for the duration of that suite.

## 4. Read measurements correctly

A benchmark result belongs to one machine, one configuration and one moment. Temperature, power policy, background work, memory pressure and the active build can change the result.

Use repeated runs and compare the same workload under documented conditions. Do not treat one score as a universal hardware ranking or a real-time guarantee.

For machine-readable output, run:

~~~sh
./build/pytyliki --profile --suite --repeat 3 --json
~~~

The command emits the versioned `pytyliki.report.v1` envelope. The profile and suite records expose machine-specific fields; the suite includes repeat metadata, checksums, integrity flags and timing statistics.

## 5. Respect the hardware boundary

- Processor discovery is read-only.
- Explicit benchmark-thread affinity is reversible and limited to the current thread's OS-permitted CPU set.
- The application does not install drivers, flash firmware or change CPU voltage/frequency, power limits, global scheduling or process-wide CPU sets.
- Core diagnostic workflows do not send automatic telemetry or require a remote service.
- Imported profiles and inspected source files are untrusted input.
- Embedded MMIO/register examples use a fake/test backend. They do not access physical registers, DMA or firmware.
- Optional integrations must be selected and configured explicitly.

When a feature describes a hardware contract, distinguish its specification and test model from a delivered physical backend. A simulated register is not a real device operation.

## Next references

- [Project README](../README.md) — scope, safety contract and feature summary.
- [Feature matrix](FEATURES.md) — current implementation boundaries.
- [Architecture](ARCHITECTURE.md) — components and data flow.
- [Benchmark statistics](BENCHMARK_STATISTICS.md) — repeatability, aggregation and interpretation.
- [Security and trust boundaries](SECURITY_AND_TRUST_BOUNDARIES.md) — untrusted input and hardware-access policy.
- [Documentation index](README.md) — technical references and maturity notes.

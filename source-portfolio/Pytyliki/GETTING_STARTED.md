# Pytyliki — Getting Started

A short first-run guide for contributors and new users.

## 1. What this project does

Pytyliki is a C11 processor-diagnostics and repeatable-measurement toolkit. It reads processor and memory facts, runs bounded CPU/memory/numerical workloads, and records results in the versioned `pytyliki.report.v1` JSON envelope. The supported Workbench uses a native CLI backend and a Python/Tk desktop front end.

**Important boundary:** processor inspection is read-only. Pytyliki does not tune clocks or voltage, change affinity or scheduling, modify firmware, or control devices. A capability report is not proof that every listed instruction was executed, and a benchmark result is not a universal hardware ranking.

## 2. Requirements

- CMake 3.16 or newer.
- A C11 compiler: GCC, Clang, or MSVC.
- Git.
- Python 3.10+ and Tkinter for the desktop Workbench.
- Windows is the currently published standalone desktop package target.

## 3. Build the native Workbench backend

From the repository root:

**Windows / MSVC**
```powershell
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release --target pytyliki-workbench-cli
.\build\Release\pytyliki-workbench-cli.exe --profile --json
```

**Linux / GCC or Clang**
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --target pytyliki-workbench-cli
./build/pytyliki-workbench-cli --profile --json
```

## 4. Run the first measurements

Get a read-only host profile:

```sh
pytyliki-workbench-cli --profile --json
```

Run a bounded measurement suite (repeat count must be from 1 to 10):

```sh
pytyliki-workbench-cli --suite --repeat 3 --json
```

On Windows, use the executable in `build/Release/` if it is not on your PATH. Keep the host, build, workload, and repeat settings with every result you compare. The suite includes a warm-up pass and emits checksums alongside measurements.

## 5. Open the desktop Workbench

Install Python 3.10+ with Tkinter, then launch the source UI:

```sh
python desktop/pytyliki_desktop.py
```

For the packaged Windows application, use the [GitHub Releases](https://github.com/Ivan-VHS/Pytyliki/releases) page.

## 6. Where to go next

Read [First build and result interpretation](docs/ONBOARDING.md), [Architecture](docs/ARCHITECTURE.md), [Feature matrix](docs/FEATURES.md), and [Security and trust boundaries](docs/SECURITY_AND_TRUST_BOUNDARIES.md). Check [CONTRIBUTING.md](CONTRIBUTING.md) before changing code.

## First contribution checklist

1. Create a feature branch.
2. Keep host inspection read-only and workloads bounded.
3. Add or update a test for the behavior you change.
4. Run the relevant build and test workflow.
5. Describe the host, compiler, command, and result in your pull request.

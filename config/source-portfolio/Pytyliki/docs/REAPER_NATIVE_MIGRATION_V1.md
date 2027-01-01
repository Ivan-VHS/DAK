# Reaper-native migration contract

**Status:** planning contract; Python cutover is not complete.  
**Target:** C11 owns the portable workstation engine and CLI; Reaper owns portable workflow/validation contracts where shared language logic is useful; Qt/C++ or another native UI host replaces Python desktop packaging.

## What must move

The verified Pytyliki backend is already C11. The known Python surface includes the desktop launcher and PyInstaller packaging path; the repository-wide inventory must also check developer scripts, test harnesses, code generators, workflow setup actions and release artifacts. Do not rewrite existing native measurement code merely to make it look like a language migration.

## Target architecture

- C11 remains authoritative for processor discovery, checked memory primitives, bounded measurement workloads and the workbench CLI.
- Reaper modules may express shared declarative test plans, validation policy and versioned report contracts, but Reaper is not required inside performance-critical measurement loops.
- The desktop launcher and packaging become native, with a reproducible CMake/Qt or Win32 build. No bundled Python interpreter, PyInstaller bootloader or Python-created release directory.
- JSON report schemas and measurement semantics remain stable across the replacement.

## Required migration gates

1. Inventory every Python file, optional Python package, PyInstaller spec, desktop entry point, CI action and test.
2. Port only actual Python-owned behavior; keep native C11 modules and their ABI intact.
3. Build the desktop launcher and portable release directly from the native build graph.
4. Run the same processor-profile and measurement fixtures through the native CLI and desktop adapter; compare report schemas and exit codes.
5. Verify that the portable ZIP contains no Python runtime, Python standard library, PyInstaller loader or Python DLL.
6. Add a CI job that runs with Python absent, then remove remaining Python-only tooling after native replacements pass.

## Safety and performance

Processor probing remains read-only. Benchmarks must preserve workload bounds and report machine facts and run configuration. Do not introduce Python or a managed runtime in hot measurement paths.

## Definition of done

A clean machine with a C11 compiler and the declared native desktop dependencies can configure, build, test, launch Workbench and produce a release archive without installing or invoking Python.

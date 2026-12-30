# Polyglot Nexus v1 — cross-repository execution contract

**Schema:** polyglot-nexus.project.v1  
**Source format:** polyglot-nexus.source.v1 (.pnx)  
**Result protocol:** polyglot-nexus.json.v1  
**Host:** DAK user-space developer/runtime integration  
**Language owner:** Reaper for .rpr semantics

## 1. Goal

Compose applications from independently implemented modules written in different languages. A project can keep C11/C++20 native code, Python tooling, JavaScript UI glue, Rust libraries and Reaper business/orchestration code in one declared application graph. A single .pnx container can hold multiple native-language cells; a cell is not a syntax splice into another language.

Nexus is an orchestration fabric, not a universal virtual machine. Each cell keeps its own compiler/runtime and process boundary. A stable JSON protocol connects cells by default. An explicitly declared native ABI is a future optimization, not an automatic cross-language shortcut.

## 2. Execution model

~~~text
.pnx source
    |
    v
Parser + manifest checks
    |
    v
Typed cell/dependency graph
    |
    v
Bounded DAG scheduler
    +----------------+------------------+
    |                |                  |
 Python runtime   C/C++ compiler     Node / Rust / Reaper
    |                |                  |
    +----------------+------------------+
                     |
               JSON result boundary
                     |
              application result
~~~

Independent cells run concurrently up to the configured host limit. A dependent cell becomes runnable when every declared dependency has completed. The scheduler does not run a dependency early or infer imports from source text. A failed cell fails the graph; remaining active processes are cancelled.

A program with independent Python, C11 and JavaScript cells can therefore execute them concurrently. A graph with dependencies executes the available frontier in parallel and preserves dependency order.

## 3. One-file source container

The .pnx format uses line-oriented delimiters:

~~~text
%% nexus 1
%% cell id=core lang=c11 deps=-
/* complete C11 translation unit */
%% end
%% cell id=logic lang=python3 deps=core
# complete Python module
%% end
%% cell id=view lang=javascript deps=logic
// complete JavaScript module
%% end
~~~

Header attributes are id, lang and optional deps. IDs are unique and stable within the file. Dependencies are comma-separated IDs or -. The parser rejects malformed headers, unknown dependencies, duplicate IDs, empty cells, oversized input and dependency cycles.

Each cell is extracted into a temporary file with its language-specific extension. The host adapter compiles or launches that source. Native-language source remains valid source for its own compiler; .pnx is the explicit outer container.

## 4. Inter-cell ABI

The default boundary is process-based JSON:

| Field | Contract |
|---|---|
| Protocol | polyglot-nexus.json.v1 |
| Input | NEXUS_INPUTS_JSON, object keyed by direct dependency ID |
| Cell identity | NEXUS_CELL_ID |
| Output | Exactly one JSON value on stdout |
| Logs | stderr only |
| Encoding | UTF-8 |
| Idempotency | One execution per cell per graph invocation |
| Failure | Non-zero exit, timeout, invalid JSON or missing toolchain fails the graph |

Data types are JSON null, booleans, finite numbers, strings, arrays and string-keyed objects. Binary buffers, handles, pointers, exceptions and language-specific class instances must be represented by versioned descriptors or transferred through an explicitly declared native/service interface. No process shares a managed heap by default.

A future C ABI fast path must define symbol ownership, calling convention, data layout, alignment, allocation/free ownership, error propagation, thread-safety, cancellation and ABI version. It must pass differential fixtures before replacing the process boundary.

## 5. Current host adapters

| Adapter | Toolchain | Behavior |
|---|---|---|
| python3 | Current Python interpreter | Isolated-mode script execution |
| javascript | Node.js | Script execution |
| c11 / c17 | cc, GCC or Clang | Compile then run a temporary executable |
| cpp20 | c++, G++ or Clang++ | Compile then run a temporary executable |
| rust2021 | rustc | Compile then run a temporary executable |
| reaper | Installed Reaper package | Invoke the hosted Reaper reference runtime |

The adapter must be installed and discoverable on the host. Rust host execution does not imply a freestanding Rust kernel target. Reaper adapter availability does not imply that all Reaper source constructs have native C17 parity. No CLR, JVM, Swift, Go, Zig, Lua, SQL, CUDA, GLSL or TypeScript runtime is claimed by this first adapter set. Those need explicit implementations and evidence.

## 6. Project manifest

Each repository contains polyglot-nexus/project.v1.json:

~~~json
{
  "schema": "polyglot-nexus.project.v1",
  "version": 1,
  "project": {
    "id": "example",
    "repository": "Ivan-VHS/Example"
  },
  "role": "project responsibility",
  "execution_boundary": "host-user-space",
  "supervisor": "Ivan-VHS/DAK/tools/polyglot_nexus.py",
  "languages": [
    {
      "id": "python3",
      "maturity": "confirmed",
      "adapter": "nexus.python3.v1",
      "evidence": "repository build/test workflow"
    }
  ],
  "policy": {
    "kernel_execution": false,
    "implicit_ffi": false,
    "network_access": "host-policy",
    "max_parallel_cells": 4
  }
}
~~~

Maturity means evidence in that repository, not global language completeness:

- confirmed: a build/runtime/tooling use is documented by the project.
- partial: the language or backend exists, but its full target path is not complete.
- specified: the project architecture assigns the language, but the required runtime/backend is not proven.
- host-adapter-required: an external provider/compiler/runtime must be configured.

A manifest is an integration declaration; it does not install a compiler, promote a feature, or prove that a built artifact works.

## 7. Resource limits and security

The host runner limits a .pnx document to 4 MiB, each cell to 1 MiB, the graph to 64 cells, each process output stream to 1 MiB, each dependency input object to 512 KiB, and concurrency to 1–32 cells. Each compile/execute stage has a caller-selected 1–600 second timeout.

The runner uses argument arrays and never invokes a shell. It passes a small environment allowlist and uses temporary per-cell directories. These controls improve predictability but are not a sandbox: child processes still execute with the current user's OS permissions and may access the network or filesystem according to host policy. Do not execute untrusted source. Use OS containers/sandboxes and explicit capability policy for untrusted workloads.

No Nexus execution path may be used for kernel, bootloader, interrupt, driver, firmware, hypervisor or other privileged code. Those targets retain native build, signing, review and boot qualification.

## 8. Ownership and promotion

- Reaper owns the .rpr language and compiler/runtime semantics.
- DAK owns host orchestration, OS services, DABI64 and system privilege policy.
- Every domain repository owns its source, build profiles, tests and domain behavior.
- Project adapters may call each other only through declared contracts; no source-tree or private-runtime import is an integration contract.
- A language becomes implemented only after adapter tests, ABI conformance, negative tests, reproducible build evidence and a supported target run exist.

## 9. Verification commands

~~~sh
python tools/polyglot_nexus.py validate polyglot-nexus/examples/mixed-languages.pnx
python tools/polyglot_nexus.py plan polyglot-nexus/examples/mixed-languages.pnx
python -m unittest discover -s tests -p 'test_polyglot_nexus.py' -v
~~~

Run the mixed-language example only on a trusted host with the required C compiler and Node.js installed.

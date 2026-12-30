# Polyglot Nexus

Polyglot Nexus is the shared, user-space execution fabric for the Ivan-VHS project family. It composes separately compiled or hosted language cells without replacing each project's compiler, runtime, build system, or authority boundary.

## What is implemented here

- A .pnx source-container parser with explicit language cells.
- Dependency validation and cycle detection.
- A DAG scheduler that starts independent cells concurrently and starts dependent cells when their inputs are ready.
- Host adapters for Python 3, JavaScript (Node.js), C11, C17, C++20, Rust 2021, and the hosted Reaper reference runtime.
- A JSON result contract between cells, per-process temporary workspaces, a bounded cell count, source/output limits and per-stage timeouts.
- Stable PNX diagnostic codes and unit tests.

This is a host-side reference runner. Process separation is not a security sandbox: a child process has the privileges of the user running it. Do not run untrusted source. It does not compile or load kernel, boot, driver, firmware or interrupt code.

## One file, multiple languages

A .pnx file is a container, not a new programming language. Each cell retains its native grammar and is extracted into a temporary source file for its selected adapter.

~~~text
%% nexus 1
%% cell id=math lang=c11 deps=-
/* ordinary C11 source */
%% end
%% cell id=glue lang=python3 deps=math
# ordinary Python source
%% end
%% cell id=ui lang=javascript deps=glue
// ordinary JavaScript source
%% end
~~~

The supported language names are python3, javascript, c11, c17, cpp20, rust2021 and reaper. Aliases include python, js, c, cpp, and rust. Additional languages require an explicit adapter; a language name in a project manifest is not proof that a compiler or runtime is installed.

## Cell protocol

- Header: %% nexus 1.
- Cell: %% cell id=NAME lang=LANG deps=ID,ID (use deps=- for no dependencies).
- End marker: %% end.
- A cell writes exactly one JSON value to stdout. Send logs and diagnostics to stderr.
- Direct dependencies are available as a JSON object in NEXUS_INPUTS_JSON.
- NEXUS_CELL_ID and NEXUS_PROTOCOL=polyglot-nexus.json.v1 identify the running cell.
- A cell may only consume declared dependency results. Output values must fit the 512 KiB input limit of the receiving cell.

The JSON contract is intentionally language-neutral. C ABI/shared-memory links may be added only as separately versioned, explicitly declared native interfaces; they are not inferred from a language pair.

## Commands

From the DAK repository root:

~~~sh
python tools/polyglot_nexus.py validate polyglot-nexus/examples/mixed-languages.pnx
python tools/polyglot_nexus.py plan polyglot-nexus/examples/mixed-languages.pnx
python tools/polyglot_nexus.py run polyglot-nexus/examples/mixed-languages.pnx --jobs 4 --timeout 60
python -m unittest discover -s tests -p 'test_polyglot_nexus.py' -v
~~~

run launches independent ready cells concurrently, up to --jobs (1–32). Dependencies are started only after all their inputs have completed. Each compile and execute stage has its own timeout (1–600 seconds).

## Ownership

- DAK owns the host-side supervisor and platform integration boundary. The runner never becomes kernel code.
- Reaper owns .rpr grammar, semantics, compiler and language runtime. Nexus invokes its hosted adapter when Reaper is installed; Nexus does not fork the language.
- Pytyliki owns host characterization and C11 workstation tooling.
- OPlague owns device/driver evidence and lifecycle tooling.
- VentuSample owns audio/DSP and C++ application behavior.
- Kaskad owns mathematical definitions, proofs and exact computation.
- SAM owns repository merge policy and GitHub orchestration.
- Potreby owns game and combat simulation.
- DIND owns production plans and its approved host adapters.
- Kungen remains a separate learning/content project and joins through its own manifest.

Each source repository declares its own polyglot-nexus/project.v1.json. The DAK federation remains file-level source import; Nexus does not rewrite upstream repositories or silently modify their build graphs.

## Language and trust boundaries

- A project may have many languages, but only declared cells with an available adapter can run.
- Native and hosted runtimes remain separate processes by default.
- Language availability, project maturity and target support are separate facts.
- Host toolchain discovery does not install compilers or grant OS/device permissions.
- The runner does not claim preemptive CPU scheduling, hard memory isolation, network isolation, or realtime guarantees.
- Freestanding kernel targets and privileged operations stay on their reviewed build/sign/boot paths.

## Maturity

The parser, graph scheduler, process adapters and JSON handoff are the first host-tested implementation slice. This does not mean every language in the DAK language catalogue is installed or executable on every machine. A target is promoted only after adapter tests, ABI fixtures, reproducible builds and target-specific evidence pass.

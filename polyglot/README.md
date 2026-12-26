# VHS Polyglot ABI — v1 compatibility + v2 admission

Duck keeps one stable native boundary and allows several implementation languages without allowing language identity to become privilege.

## ABI layers

- **ABI v1** remains available for existing C11, C++17 and C# (.NET 8+) host integrations. Its structures and entry points are unchanged.
- **ABI v2** adds bounded module metadata, strict language identifiers, version negotiation, capability/effect admission, memory and execution budgets, and a caller-owned fixed-capacity registry.
- **DABI64 is separate.** It is the Duck process/syscall ABI. Polyglot metadata admission does not create a process, enter kernel mode, load a driver or issue a syscall.
- Neither v1 nor v2 is a dynamic loader, sandbox or module execution engine. Passing admission is only one prerequisite for a separately designed, capability-brokered user-space lifecycle.

## Language ownership

The canonical metadata profile recognizes the 15 language IDs in the requested Duck/Mora tables, plus the experimental Ada/SPARK identifiers already present in this branch. Identifier recognition is not a compiler/runtime support guarantee.

| Language | Responsibility | Boundary |
|---|---|---|
| C11 (`c11`) | Native ABI, freestanding contracts and kernel-facing C | Fixed-width C ABI |
| C++17 (`cpp17`) | Mora host UI, applications and graphics frontends | User mode behind C ABI |
| Rust (`rust`) | Memory-safe user/driver adapters | `no_std` facade; target qualification |
| Reaper (`reaper`) | System policy, services and orchestration | Typed policy, no implicit privilege |
| Pytyliki (`pytyliki`) | Qualified hardware mechanisms and native utilities | Explicit kernel capability |
| x86-64 Assembly (`x86_64-asm`) | Entry, interrupts, context and CPU primitives | x86-64-specific objects |
| Python (`python`) | Build, test, automation and diagnostics | Host process only |
| C# (`csharp`) | Settings and host interop | Versioned P/Invoke; never kernel code |
| TypeScript (`typescript`) | Browser/host UI glue | Host or web sandbox |
| QML (`qml`) | Declarative Qt Quick views/widgets | Qualified Qt Quick host |
| Lua (`lua`) | GUI/application scripting | Sandboxed with explicit limits |
| Zig (`zig`) | Experimental freestanding/native backend candidate | Blocked until ABI/toolchain qualification |
| Odin (`odin`) | Graphics, 3D and game-runtime adapter | Target-qualified user mode |
| Dart (`dart`) | Animation and UI tooling adapter | Supported user-space host |
| GLSL (`glsl`) | GPU shader and visual-effect artifacts | Compiled against named GPU/API profile |
| Ada (`ada`) / SPARK (`spark`) | Experimental safety/formal verification | Proof/toolchain evidence required |

The full 19-layer OS and 25-layer Mora matrix is in [`language-surfaces.v2.json`](language-surfaces.v2.json). Assembly is x86-64-specific; QML/TypeScript/Lua are UI or scripting surfaces; GLSL is a shader artifact, not a driver.
The final authority for privileged operations remains Duck's kernel Capability Ledger. A language name, module descriptor or successful compile does not grant a capability.

Zig, Ada and SPARK identifiers are recognized for metadata and policy planning only. They are not compiler-conformance claims: Reaper blocks their adapters until their freestanding/target ABI or formal-proof evidence is independently qualified.

## ABI v2 contract

The v2 descriptor includes:
- major/minor ABI version and struct_size;
- bounded module ID, module version, language ID and language version;
- required capability bits and declared effect bits;
- explicit memory and execution budgets;
- flags and reserved fields that must be known and zero respectively.

The host policy independently supplies the granted capabilities, allowed effects and maximum budgets. Admission succeeds only when every requested bit is known and granted and both resource budgets fit the host policy. Each declared effect also requires its matching capability (for example, WRITE_STORAGE requires FILE_WRITE and NETWORK requires NETWORK_CLIENT); a descriptor cannot declare an effect without declaring the authority it consumes. Unknown language IDs fail closed.

The static registry:
- uses caller-provided storage, a hard limit of 64 entries and no malloc;
- copies validated strings into bounded records;
- rejects duplicate IDs and full capacity;
- supports find, indexed enumeration, unregister, count and clear;
- reconciles a changed host policy and prunes metadata entries that no longer fit;
- retains no caller-owned descriptor or string pointers.

Registry operations must be serialized by the host. Policy reconciliation removes stale admission records only; it does not stop or unload a running module. The lifecycle manager must stop/restrict affected modules before or alongside reconciliation. The registry is metadata only; a production loader still needs a separate, audited lifecycle, signature/trust policy, isolation, cancellation, health checks and rollback.

## Rust facade

polyglot/rust provides a dependency-free no_std wrapper for synchronous metadata validation. It borrows UTF-8 strings only for the duration of the call and delegates admission to the canonical C implementation. It does not load or execute Rust modules.

## Build and test

C11 and C++17 ABI tests plus the v2 admission/registry suite:

~~~sh
cmake -S polyglot -B build/polyglot -DCMAKE_BUILD_TYPE=Release
cmake --build build/polyglot --config Release --parallel
ctest --test-dir build/polyglot -C Release --output-on-failure
~~~

Run Rust integration tests against the just-built native library:

~~~sh
VHS_POLYGLOT_NATIVE_DIR=build/polyglot/bin cargo test --manifest-path polyglot/rust/Cargo.toml --all-targets
~~~

On Linux, add the native directory to LD_LIBRARY_PATH; on macOS use DYLD_LIBRARY_PATH; on Windows add the directory to PATH. The test suite links the C ABI v2 implementation and checks both successful and denied admission paths.

For the existing .NET 8 ABI v1 smoke test, set VHS_POLYGLOT_NATIVE_DIR to build/polyglot/managed-native, then run:

~~~sh
dotnet run --project polyglot/csharp/VhsPolyglot.Smoke.csproj -c Release
~~~

CI runs C/C++ ABI tests, the Rust facade and C# host smoke checks on the configured platform matrix. The language-surface validator checks the 44-row ownership matrix. Passing identifier admission does not prove any compiler, runtime, kernel, driver or native desktop session.

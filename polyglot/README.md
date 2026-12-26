# VHS Polyglot ABI — v1 compatibility + v2 admission

Duck keeps one stable native boundary and allows several implementation languages without allowing language identity to become privilege.

## ABI layers

- **ABI v1** remains available for existing C11, C++17 and C# (.NET 8+) host integrations. Its structures and entry points are unchanged.
- **ABI v2** adds bounded module metadata, strict language identifiers, version negotiation, capability/effect admission, memory and execution budgets, and a caller-owned fixed-capacity registry.
- **DABI64 is separate.** It is the Duck process/syscall ABI. Polyglot metadata admission does not create a process, enter kernel mode, load a driver or issue a syscall.
- Neither v1 nor v2 is a dynamic loader, sandbox or module execution engine. Passing admission is only one prerequisite for a separately designed, capability-brokered user-space lifecycle.

## Language ownership

| Language | Duck responsibility | Boundary |
|---|---|---|
| C11 | Stable ABI implementation and low-level compatibility anchor | Fixed-width C ABI |
| C++17 | Mora host UI and host-side applications | Thin extern-C adapter |
| C++17 v2 facade | Host-side module clients | Fixed-capacity Registry wrapper over the same C ABI |
| Rust | Optional memory-safe user-space or driver adapter | no_std facade over the C ABI; target qualification required |
| Reaper | System policy, service contracts and orchestration | Typed policy contracts; no implicit kernel authority |
| Pytyliki | Qualified hardware-facing mechanisms and bounded native operations | Explicit DAK capability and device adapters |
| x86-64 Assembly | Entry, interrupt, context-switch and CPU primitives | Architecture-specific objects only |
| Zig | Experimental freestanding backend candidate | Blocked until backend and ABI qualification |
| Ada/SPARK | Safety contracts and formal-verification candidate | Blocked until toolchain and proof evidence |
| Python | Build, test, diagnostics and host tooling | Host process only |
| C# | Existing explicit host interop | Versioned P/Invoke; never kernel code |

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

CI runs the C/C++ ABI tests, linked Rust FFI integration tests and C# v1 smoke test on Windows, Linux and macOS. CI evidence qualifies only the tested toolchain and platform. It does not establish a native Duck kernel or driver runtime.

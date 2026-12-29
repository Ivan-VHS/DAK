# Optional Rust Linux EDAC adapter v1

Pytyliki keeps platform inspection read-only. The Linux EDAC reader is an optional
Rust static library behind the existing C11 platform adapter.

## Build

The feature is disabled in the normal workstation build. Enable it explicitly on
Linux with a Rust toolchain available on `PATH`:

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DPYTYLIKI_ENABLE_RUST_EDAC=ON
cmake --build build --parallel
cargo test --manifest-path adapters/linux-edac/Cargo.toml
ctest --test-dir build --output-on-failure
```

When disabled, the stable C API remains linkable and returns `-10` after validating
its arguments; `events_added` is set to zero. An invalid argument returns `-1`.

## Bounds and ownership

The Rust adapter reads only the caller-selected sysfs root. It does not write to
sysfs, change device policy, or infer CPU attribution. Directory depth, visited
directories, pending directory entries, event count, source-identity length, and
counter-file reads are bounded. A counter payload larger than 64 bytes is rejected.
The C bridge appends validated normalized events to the caller-owned evidence
ledger; the caller retains ownership of the ledger and its lifetime.

The Rust and C event structures use a `repr(C)`/C ABI layout. The integration
workflow builds the opt-in path, runs Rust unit tests, then executes the C ABI
integration test against a temporary sysfs-shaped directory.

# DAK executable format and tools (v1.0)

.dak is a versioned executable container, not a host-native PE, ELF or Mach-O image. DAKEXE 1.0 embeds a WebAssembly 1.0 core module targeting wasm32-wasip1, a UTF-8 JSON manifest and a SHA-256 digest of the module.

## Reference CLI

Requires Python 3.10+ (standard library only). For execution, install a compatible Wasmtime runtime.

```sh
python formats/dak-exec/dak_exec.py pack --manifest app.json --module app.wasm --out app.dak
python formats/dak-exec/dak_exec.py verify app.dak
python formats/dak-exec/dak_exec.py inspect app.dak
python formats/dak-exec/dak_exec.py extract app.dak app.wasm
python formats/dak-exec/dak_exec.py run app.dak -- --help
```

The run command verifies the complete envelope before extracting the module to a temporary directory and starting Wasmtime through an argument vector (never a shell). It grants no host directories, network access or devices by default.

## Security boundary

SHA-256 detects payload corruption; it does not authenticate a publisher. DAKEXE 1.0 has no signature scheme or key trust store. Native PE/ELF/Mach-O images are rejected. Declared WASI capabilities do not grant permissions: the host runtime remains authoritative.

## Compatibility model

A .dak container can be moved between Windows, Linux, macOS and DAK hosts when the target WASI runtime and required host adapters are available. Native launchers are built separately for each OS. The DAK kernel's in-process WASI/DABI64 adapter is still planned and is not yet hardware-validated.

Normative layout: docs/DAK_EXECUTABLE_FORMAT_V1.md.
Implementation and tests: formats/dak-exec/.

# DAK executable container — normative format v1.0

Status: implemented reference baseline. All integer fields are little-endian. A conforming reader MUST reject unknown major versions, unknown flags, unsupported payload kinds, invalid offsets, integer overflow, non-zero reserved fields and payload hashes that do not match.

## 1. Container layout

The file consists of one 96-byte header, a UTF-8 JSON manifest, zero padding up to the next 8-byte boundary, and one WebAssembly 1.0 core module. No trailing bytes are permitted in v1.0.

| Offset | Width | Field | Required value / meaning |
|---:|---:|---|---|
| 0 | 8 | magic | ASCII DAKEXE followed by CR LF |
| 8 | 2 | format_major | 1 |
| 10 | 2 | format_minor | 0 |
| 12 | 4 | header_size | 96 |
| 16 | 4 | flags | 0 in v1.0 |
| 20 | 4 | payload_kind | 1 = WebAssembly core module, wasm32-wasip1 |
| 24 | 4 | manifest_format | 1 = UTF-8 JSON object |
| 28 | 4 | reserved | zero |
| 32 | 8 | manifest_offset | 96 |
| 40 | 8 | manifest_size | 1..1,048,576 bytes |
| 48 | 8 | payload_offset | align8(manifest_offset + manifest_size) |
| 56 | 8 | payload_size | 8..536,870,912 bytes |
| 64 | 32 | payload_sha256 | SHA-256 of exactly the payload bytes |

The payload starts with the WebAssembly 1.0 magic/version bytes 00 61 73 6d 01 00 00 00. Alignment bytes between the manifest and payload MUST be zero. The exact file size MUST equal payload_offset + payload_size; readers must check additions for overflow before using offsets.

## 2. Manifest

The manifest is a UTF-8 JSON object:

```json
{
  "schema": "dak.manifest.v1",
  "name": "application-id",
  "version": "1.0.0",
  "target": "wasm32-wasip1",
  "abi": "dak-wasi-v1",
  "entrypoint": "_start",
  "capabilities": [],
  "minimum_runtime": "wasmtime-17"
}
```

The JSON Schema is in formats/dak-exec/dak.manifest.v1.schema.json. capabilities is a declaration, not a grant. The host runtime configuration remains authoritative. Duplicate keys, unknown properties, malformed UTF-8/JSON and invalid required fields are rejected by the reference CLI.

## 3. Runtime and OS compatibility

The same .dak payload is portable across Windows, Linux and macOS when a compatible Wasmtime runtime is installed and the application uses the WASI Preview 1 interface supported by that runtime. The host-side launcher is built separately for each OS (PE on Windows, ELF on Linux, Mach-O on macOS). The .dak container itself is not directly executable by the host kernel without a launcher/runtime.

| Host | Launcher | Payload | Execution path |
|---|---|---|---|
| DAK OS | DABI64/WASI service adapter (planned) | same WASI module | DAK process boundary → WASI runtime |
| Windows 10/11 x86_64 | PE launcher + Wasmtime | same .dak | dak-exec run → Wasmtime |
| Linux x86_64 / aarch64 | ELF launcher + Wasmtime | same .dak | dak-exec run → Wasmtime |
| macOS arm64 / x86_64 | Mach-O launcher + Wasmtime | same .dak | dak-exec run → Wasmtime |

The current reference CLI is Python 3.10+ and uses only the standard library for packaging and verification. OS-specific installers and a DAK-kernel in-process WASI engine remain follow-on work. Cross-platform CI is configured; its remote Windows/macOS results are not yet available.

## 4. Security properties and non-goals

- SHA-256 binds the payload to the digest stored in the header. It detects corruption, but does not authenticate a publisher because an attacker can recompute the digest.
- Version 1.0 does not define digital signatures, certificate chains or key revocation. A file MUST NOT be called signed based only on the hash.
- A verifier MUST enforce size ceilings and checked arithmetic before allocation, seek or copy operations.
- dak-exec run invokes Wasmtime with an argument vector, never through a shell. It grants no directories, network access or devices by default.
- Native code, PE/ELF/Mach-O payloads, privileged syscalls and automatic host capability grants are out of scope for v1.0.

## 5. Conformance tests

The reference suite covers valid pack/verify/extract round trips, hash mismatch, bad magic, truncated header, unsupported version, non-zero reserved fields and padding, malformed JSON, duplicate keys, unsupported WebAssembly payloads, output aliasing and accidental overwrite. Cross-host CI runs the same tests on Windows, Linux and macOS when GitHub Actions executes the workflow.

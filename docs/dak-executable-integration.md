# DAK executable integration

DAK is the format owner and the operating-system integration point for DAKEXE v1.0.

## Implemented reference baseline

- The .dak envelope is a 96-byte little-endian header, a UTF-8 JSON manifest, zero-filled 8-byte alignment padding, and one WebAssembly 1.0 core module.
- The payload target is wasm32-wasip1 and the runtime ABI identifier is dak-wasi-v1.
- The Python 3.10+ standard-library reference CLI implements pack, verify, inspect, extract and run.
- The verifier rejects unsupported versions and flags, incorrect offsets, malformed or duplicate-key manifests, invalid padding, non-WASM payloads, and SHA-256 mismatches.
- The runner calls Wasmtime without a shell and grants no directory, network or device capabilities by default.

## OS integration boundary

The .dak file is portable data; it is not directly executable by the Windows, Linux or macOS kernel. Each host needs a native launcher and compatible Wasmtime installation. DAK OS additionally needs a DABI64/WASI adapter integrated with its process loader and security policy. That adapter remains planned and is not claimed as hardware-validated.

## Trust model

SHA-256 protects integrity only. It does not identify the publisher. Digital signatures, certificate chains, revocation and a trusted key store are explicitly outside v1.0.

---
applyTo: "**/*.py,**/*.rs,**/*.rpr,**/*.opl,**/*.oplag,**/*.c,**/*.h,**/*.swift,**/*.slint,**/*.mjs,**/*.js,**/*.sh,**/*.css,**/*.html"
---

# OPlague — language-aware engineering harness

Read `AGENTS.md`, `.github/copilot-instructions.md`, the device-evidence contract and parser limits before editing.

## Language ownership and rules

- **Rust (`.rs`)** owns the existing OPlague core, desktop and hardware-inspection crates. Keep parsing memory-safe, bounded and explainable; preserve crate boundaries and the read-only default.
- **Python (`.py`)** owns host tooling and evidence/report adapters. Treat every file and metadata record as untrusted; do not promote heuristics into verdicts.
- **OPL (`.opl`)** owns OPlague-specific inspection expressions. Keep its grammar and semantics separate from OPLAG and Reaper unless a versioned migration explicitly links them.
- **Reaper (`.rpr`)** remains the shared language/policy integration layer, not a replacement for OPL's domain semantics.
- **C (`.c`, `.h`)** is used only at documented native/ABI boundaries. Check integer overflow, buffer lengths, alignment, pointer lifetime and error translation.
- **Swift (`.swift`)**, **JavaScript/MJS (`.js`, `.mjs`)** and **Slint (`.slint`)** are presentation/adaptation surfaces; they cannot claim device-driver compatibility without source-attributed backend evidence.
- **Shell (`.sh`)** is build glue; no implicit privileged action, driver installation, service mutation or host modification.
- **HTML/CSS** must not leak local identifiers or inventory. Keep reports accessible and redact serials, secrets, personal paths and proprietary payloads.

## Required verification

- Rust: `cargo fmt --all -- --check`, `cargo clippy --workspace --all-targets -- -D warnings`, and `cargo test --workspace` where the relevant workspace is available.
- Python: run focused unittest cases and compile the changed tools.
- Native C: run the owning CMake/CTest target and sanitizer checks where available.
- Swift/Slint/JS: use their existing package/build targets and parser/contract fixtures.
- Shell: run `bash -n` and existing workflow static analysis.
- Cover malformed/truncated inputs, archive traversal, decompression limits, parser budget exhaustion and stable provenance.

Never equate a hash with a signature, a signature with publisher trust, or a hardware-ID match with compatibility. No install/load/firmware write path is permitted by an inspection-only change.
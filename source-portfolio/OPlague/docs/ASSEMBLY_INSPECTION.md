# Assembly source inspection

OPlague exposes a bounded, read-only assembly source inventory through
`oplague_core::assembly::inspect_assembly_source`.

The inspector records candidate labels, directives and instruction mnemonics,
estimates a likely instruction-set family (x86, x86-64, ARM32, AArch64 or
RISC-V), and flags a narrow list of instructions that may require privileged
execution context. Duplicate labels and conflicting architecture markers are
reported as observations, not as a complete assembler diagnostic.

## Trust boundary

This module accepts source text supplied by its caller. It does not open paths,
invoke NASM/GAS/LLVM, assemble bytes, link objects, load binaries, execute
instructions, install drivers or change device/host state. It is not a complete
grammar or opcode validator. Imported source remains untrusted evidence.

## Resource limits

- Source: 1 MiB maximum UTF-8 bytes.
- Lines: 65,536 maximum.
- Line length: 4,096 UTF-8 bytes maximum.
- Retained labels, instructions, directives and diagnostics: 2,048 per category.

Counts remain exact when retained findings are truncated. Architecture and
dialect are best-effort hints and must not be treated as compatibility
certification.

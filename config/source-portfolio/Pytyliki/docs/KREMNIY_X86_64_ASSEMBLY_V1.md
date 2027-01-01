# KREMNIY x86-64 encoder and ELF64 object writer v1

## Scope

KREMNIY now exposes a fixed-capacity, no-allocation x86-64 encoding API and
an ELF64 ET_REL writer that packages caller-supplied machine-code bytes into
a relocatable object containing:

- an executable .text section;
- a null symbol, a section symbol and one global STT_FUNC symbol;
- .symtab, .strtab and .shstrtab sections;
- deterministic little-endian ELF64 metadata.

The encoder uses architectural register numbers RAX=0 through R15=15 and
returns bytes in a caller-owned 4 KiB output record. It currently supports the
explicit opcode set in kremniy_x86_64.h (register/immediate moves, selected
integer ALU operations, push/pop, indirect call/jump, syscall, int3, leave,
nop and ret).

## Safety and limits

- At most 256 typed instructions and 4096 encoded bytes per call.
- No heap allocation, file access, instruction execution, syscalls or MMIO.
- Invalid registers, unsupported operations and out-of-range immediates return
  stable status codes.
- ELF text is limited to 64 KiB; symbol names are limited to 128 bytes.
- The ELF writer accepts a caller-owned byte slice and a bounded ASCII symbol
  name. Callers must not overlap input and output buffers.
- Insufficient output capacity is reported before output is modified.

## Deliberate boundary

This is a tested native encoding/object-emission subset, not a complete
NASM/GAS replacement, x86 ISA database or general-purpose linker. It does not
yet parse source text, resolve labels, emit relocation records, support all
addressing modes, SIMD/FPU instruction sets or all privilege extensions.
Source-level assembly semantics remain outside the Pytyliki native mechanism
boundary.

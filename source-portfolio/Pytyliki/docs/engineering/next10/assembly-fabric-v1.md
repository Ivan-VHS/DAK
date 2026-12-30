# NEXT-10: KREMNIY x86-64 assembler mechanisms

## Known / Inferred / Unknown
- **Known:** Pytyliki has a deterministic ELF64 probe writer and a C11 native core. This branch adds a caller-owned-buffer x86-64 encoder and an ELF64 ET_REL writer for supplied code bytes.
- **Inferred:** Existing ELF helpers suit a minimal object with .text, .symtab, .strtab and .shstrtab, but not yet relocations or a general linker.
- **Unknown:** Strict-warning, sanitizer and independent readelf acceptance on the branch remain unverified until CI runs.

## Ten-stage rolling horizon
| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect C11 ownership, KREMNIY ELF writer and CI | Starting repository state | Existing API, CMake and test inventory | Preserve bootstrap/ABI boundary | High | Verified |
| 2 | Define fixed-capacity x86-64 encoder contract | Stage 1 | Header documents register numbering and no-allocation behavior | Avoid misrepresenting subset as complete ISA | High | Verified |
| 3 | Implement bounded register/immediate/control encoding | Stage 2 | Machine-byte vectors and negative range/register tests | REX/ModRM corner cases | Medium | In progress |
| 4 | Generalize ELF64 ET_REL emission from caller-supplied code | Stage 2 | ELF header/section/symbol assertions | Section offsets and symbol-table indices | Medium | In progress |
| 5 | Integrate source, header and tests into CMake/install | Stages 3–4 | Core target, CTest and install list include module | Avoid omitted installed public header | Medium | In progress |
| 6 | Compile changed C with strict warnings as errors | Stage 5 | C11 with Werror, Wconversion and Wshadow passes | Compiler differences may surface | Medium | Ready |
| 7 | Run full CMake/CTest and ASan/UBSan | Stage 6 | CI build and sanitizer jobs pass | Existing suite may surface baseline failures | Medium | Ready |
| 8 | Verify generated object with readelf and objdump | Stage 4 and 7 | ELF64/ET_REL/x86-64 sections and decoded text match | Tool output format can differ | Medium | Predicted |
| 9 | Add relocations, expressions and a multi-section object model | Stages 4–8 | Versioned ELF relocation fixtures and round-trip tests | Requires a real symbol/relocation contract | Low | Predicted |
| 10 | Review PR and refresh native toolchain roadmap | Stages 6–9 | Green checks and explicit feature matrix | Review may request narrowing the API | Medium | Predicted |

## Current milestone
Implemented on branch feature/assembler-fabric-v1-20261209: bounded x86-64 encoding, ELF64 ET_REL writing, CMake wiring and regression tests. No local or remote build result has yet been observed. Main remains unchanged.

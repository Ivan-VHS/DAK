# NEXT-10: Native Assembly integration

**Repository:** Ivan-VHS/Pytyliki  
**Primary workstream:** Hardware & Native Engineering  
**Primary language:** Pytyliki; C11 remains the existing native bootstrap/ABI implementation anchor; Assembly is target-specific support code  
**Status:** core integration and conformance wiring added; CI evidence pending

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Audit existing Assembly sources, native toolchain contract and ABI bridge | Identify GNU AS, NASM, MASM and target-specific sources; inspect CMake and tests | Avoid creating a second assembler framework | High | Verified |
| 2 | Define a stable C ABI for architecture Assembly capabilities | Status codes, feature bits, pointer validation and fallback behavior are explicit | Keep Assembly entry points private to the C wrapper | High | Verified |
| 3 | Link x86-64 System V GNU AS into the native core | Root CMake compiles CPUID and CPU-relax sources; CTest verifies CPUID values against the compiler intrinsic | Limit the GNU ELF bridge to compatible Linux x86-64 builds | High | In progress |
| 4 | Link Windows x64 MASM equivalents | MASM sources preserve RBX and obey Windows x64 argument registers/unwind metadata | Windows runner/build evidence is still required | Medium | In progress |
| 5 | Link AArch64, ARM Thumb-2 and RISC-V64 CPU-relax hints | Each target adds only its own source and compile-time feature bit | Require target toolchain/processor identity; unsupported builds use the C fallback | Medium | In progress |
| 6 | Integrate GNU AS/NASM ABI fixtures into the root CMake and CTest graph | A clean root build compiles the fixture and tests the shared C ABI | Keep NASM optional at configure time but mandatory in the conformance workflow | High | In progress |
| 7 | Cross-assemble embedded and cross-ISA sources in CI | Cortex-M4, AArch64 and RISC-V64 assembler commands produce object files | Compile-only evidence does not prove execution on physical targets | Medium | Predicted |
| 8 | Verify sanitizer, clean rebuild and opt-out behavior | ASan/UBSan run reports no invalid memory access; assembly opt-out builds and uses the defined portable fallback | Check both enabled and disabled configurations | Medium | Predicted |
| 9 | Verify ABI and platform matrix | No public structure layouts change; compare System V, Win64 and embedded calling conventions | MASM requires a Windows x64 runner | Medium | Predicted |
| 10 | Reforecast broader Assembly-backed primitives | Select only measured leaf operations with stable C contracts and scalar references | No arbitrary instruction execution or privileged hardware effects | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** the repository already contains GNU AS and NASM x86-64 fixtures, a MASM CPU-relax source, an ELF64 writer and a C CPUID wrapper; the old root CMake did not link the CPUID source or CPU-relax source.
- **Inferred:** Root CMake/CTest integration is the missing step between the standalone interoperability fixture and the native workstation core.
- **Unknown:** Whether all CI jobs, especially Windows MASM, pass on this branch; this task does not claim hardware-in-the-loop execution.

# NEXT-10: Fail-closed memory-map lookup

**Repository:** Ivan-VHS/Pytyliki  
**Primary workstream:** Hardware & Native Engineering  
**Primary language:** Pytyliki; C11 remains the existing native bootstrap/ABI implementation anchor  
**Status:** implementation and regression coverage added; CI/build evidence pending

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect the memory-map contract, lookup callers, test target and workstream ownership | Read current map API, CMake target and low-level contract tests | Avoid changing ABI or bus behavior | High | Verified |
| 2 | Reject invalid lookup requests | Reject zero size, unknown required flags, invalid address width and overflowing request end | Keep lookup allocation-free and bounded | High | In progress |
| 3 | Fail closed on malformed region entries | Reject unknown region flags, invalid alignment, invalid permission combinations and overflowing/out-of-width region ranges | Avoid treating corrupt metadata as a valid address region | High | In progress |
| 4 | Add malformed-map regression vectors | Cover unknown flags, target-width overflow, region-end overflow and invalid address width | Preserve valid lookup behavior | High | In progress |
| 5 | Compile the low-level contract target with strict C11 warnings | pytyliki-low-level-contract-tests builds without warnings promoted by the target | Existing unrelated CI failures may block aggregate jobs | Medium | Predicted |
| 6 | Run focused CTest coverage | low-level-hardware-contract-tests passes | Diagnose only the affected test and preserve other contracts | Medium | Predicted |
| 7 | Run sanitizer coverage where supported | ASan/UBSan run reports no invalid arithmetic or memory access in the focused suite | Toolchain availability varies | Medium | Predicted |
| 8 | Check ABI and structure stability | No public structure, enum value, function signature or ABI version changes | Header contract comment must remain descriptive only | High | Predicted |
| 9 | Review cross-platform compiler behavior | GCC/Clang and MSVC-compatible builds accept the implementation | Use portable C11 expressions only | Medium | Predicted |
| 10 | Reassess native memory and range APIs | Record follow-up candidates only where tests expose a concrete gap | Do not claim a complete memory runtime from this lookup fix | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** pl_ll_memory_map_add validates regions before inserting them; pl_ll_memory_map_find is public and consumes caller-owned map data; CTest already contains low-level-hardware-contract-tests.
- **Inferred:** The caller may mutate a public map structure after insertion, so lookup must not trust every stored field blindly.
- **Unknown:** Whether all supported CI toolchains and sanitizer jobs are currently green; no local native build was executed for this task.

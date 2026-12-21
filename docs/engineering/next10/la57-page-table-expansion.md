# Next-10 forecast — x86-64 LA57 page-table expansion

**Task:** 2026-12-15-la57-page-table-expansion  
**Repository:** Ivan-VHS/DAK  
**Current state:** implementation committed to the feature branch; verification and adjacent legacy-path audit remain open.  
**Evidence rule:** a source edit is not a passing test. CI/QEMU claims are made only from checks attached to the current branch head.

## Known / inferred / unknown

- **Known:** the active boot/build-iso.sh source graph compiles foundation/page_table.c and kernel/arch/x86_64/paging.c. The previous implementation hard-coded four levels and the takeover rejected CR4.LA57.
- **Known:** pinned Limine v12.11.1 configuration supports max_paging_mode and min_paging_mode, including x86-64 4level and 5level.
- **Known:** the active page-table API has compatibility wrappers for four levels and additive level-aware APIs for four/five levels.
- **Inferred:** requesting max 5level with min 4level lets Limine select five levels where the processor and loader's address-space constraints permit it, while preserving the four-level fallback.
- **Unknown until CI:** whether the current environment's QEMU/OVMF combination exercises a five-level CPU profile and whether all boot smoke markers remain stable.
- **Known but not migrated here:** disconnected legacy Multiboot2 kernel/src/memory.c and an older alternate kernel/arch/x86_64/virtual_memory.c still contain four-level assumptions. They are not listed by the active Limine ISO source graph or the root CMake target. They need a separate ownership/build-contract decision before code edits.

## Ten-step rolling forecast

| # | Work item | Evidence / acceptance | Risk and contingency | Confidence / status |
|---:|---|---|---|---|
| 1 | Trace the four-level ceiling through active paging code | Confirm the hard-coded depth, path arrays, canonical-address width and LA57 rejection | Avoid confusing ISA-defined 512-entry tables with software limits | High — complete |
| 2 | Generalize the page-table API and traversal | Four/five-level create, clone, map, translate, protect, unmap and destroy paths; old APIs keep four-level behavior | Keep structure layout and existing function signatures stable | High — implemented, review pending |
| 3 | Integrate hardware mode detection | Read CR4.LA57, validate CPUID leaf 7 ECX[16], clone the inherited hierarchy with its actual depth | Never toggle LA57 after paging is active | High — implemented, review pending |
| 4 | Configure the bootloader to prefer maximum supported paging depth | Limine max 5level, min 4level in the kernel entry | Loader may fall back for CPU/HHDM constraints | High — implemented, boot evidence pending |
| 5 | Add boundary and operational regression tests | Test 48/57-bit canonical boundaries, LA57 mapping, protection, clone and unmap; register with CTest | Ensure the host model tests both levels, not just the helper | High — implemented, CI pending |
| 6 | Run host C11 tests with sanitizers | CMake build and ctest -R dak-page-table pass on current head | Fix compiler warnings, ownership leaks or ASan/UBSan findings | Medium — pending CI |
| 7 | Build the freestanding x86-64 image | Pinned-toolchain ELF build succeeds with warnings as errors | Verify linker layout and CPUID bridge code compile freestanding | Medium — pending CI |
| 8 | Verify BIOS and UEFI boot paths | QEMU boot logs show successful owned-CR3 takeover; exercise LA57 and non-LA57 profiles where available | If runner lacks LA57, keep host tests and report hardware limitation explicitly | Medium — pending CI |
| 9 | Reconcile other kernel paths and interfaces | Inventory all kernel source graphs; either migrate or explicitly retire stale four-level implementations | Do not edit disconnected code without a build/test owner; keep it out of claims | Medium — open |
| 10 | Review, publish PR and record exact checks | PR diff reviewed; CI results tied to latest head SHA; no merge without review | Amend the branch and rerun checks after any correction | High — PR/CI pending |

## Executed changes in this branch

- Added level-aware page-table APIs and a runtime paging_levels field in the existing reserved byte.
- Generalized tree traversal, path buffers, canonical-address validation and ancestor reclamation.
- Added LA57 CPU detection to the paging takeover and removed the unconditional five-level rejection.
- Set the Limine entry's maximum paging mode to five levels with a four-level minimum.
- Added five-level host regression cases and registered the test with CMake/CTest.
- Updated the paging contract documentation and boot-image CI path filters.

## Verification receipt

No local CMake/CTest or QEMU run is claimed from this environment. The branch's GitHub checks are the source of truth for host, freestanding and boot evidence; update this section with their exact result and commit SHA after completion.
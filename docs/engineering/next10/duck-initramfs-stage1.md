# NEXT-10 — Duck initramfs handoff in the primary Stage 1 image

**Task:** `duck-initramfs-stage1`  
**Branch:** `feat/duck-initramfs-stage1`  
**Target:** x86_64, pinned Limine BIOS and UEFI paths  
**Outcome:** include a reproducible early-userspace payload in the primary boot image and validate it before the Stage 1 success marker. This task deliberately does not implement archive extraction or process execution.

## Known / Inferred / Unknown

- **Known:** `native/initramfs/mkinitramfs.py` already creates deterministic, path-safe `newc` archives.
- **Known:** `native/kernel/src/initramfs.c` already contains a freestanding-compatible bounded CPIO validator and focused negative tests.
- **Known:** the primary `boot/build-iso.sh` and `kernel/boot/entry.c` paths did not use that generator or validator.
- **Known:** the primary kernel has no VFS mount, executable loader, process manager, PID 1 or scheduler runtime.
- **Inferred:** reusing the existing generator and validator is safer than adding a second archive implementation.
- **Unknown:** whether the full GitHub Actions BIOS/OVMF boot matrix succeeds for this change; that evidence must come from CI.
- **Unknown:** compatibility with physical firmware and hardware; this change does not add physical-device testing.

## Rolling forecast

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect repository policy, primary boot path, initramfs generator, validator and CI | None | Source tree and exact ownership boundaries recorded | Keep host shell and kernel runtime separate | High | Verified |
| 2 | Define the module contract, name, size ceiling and honest maturity boundary | Stage 1 | Limine module string, 64 MiB cap and validation-only semantics documented | Reject unknown, duplicate or oversized payloads | High | Verified |
| 3 | Stage a deterministic root layout and CPIO archive in the primary ISO build | Stage 2 | ISO builder writes a non-empty `boot/initramfs.cpio` from normalized rootfs | Preserve SOURCE_DATE_EPOCH and stable file modes | High | Implemented; CI pending |
| 4 | Pass the payload through Limine as the named `duck-initramfs` module | Stage 3 | Generated config and ISO both contain the matching module path/string | Fail closed if module handoff is absent | High | Implemented; CI pending |
| 5 | Discover and validate the module in the freestanding kernel | Stage 4 | Boot log reports bounded `newc` validation before the success marker | Cap module count and archive bytes; reject malformed CPIO | High | Implemented; CI pending |
| 6 | Register the same validator and existing negative tests in root CMake/CTest | Stage 5 | CMake target links the C11 validator and test executable | Keep freestanding source free from hosted dependencies | High | Implemented; CI pending |
| 7 | Require the payload marker in BIOS and OVMF QEMU smoke tests | Stage 5 | Missing marker causes failure in both firmware modes | Keep failure diagnostics in serial logs | High | Implemented; CI pending |
| 8 | Update build, rootfs and maturity documentation | Stages 3–7 | Docs distinguish archive validation from extraction, VFS and process execution | Do not imply a functioning shell or desktop | High | Implemented |
| 9 | Run the full GitHub BIOS/UEFI boot workflow and repair any failures | Stages 3–7 | Green CMake/CTest, image build and two QEMU firmware runs | Toolchain or boot protocol regressions are CI blockers | Medium | Predicted |
| 10 | Review the branch diff and record the verified result / next kernel gate | Stage 9 | Draft PR carries test evidence and remaining gaps | Do not merge or publish a release as part of this task | High | Predicted |

## Implementation boundary

This work makes the initramfs a real, named and validated boot payload. It does not turn it into a mounted filesystem. The next native gates are memory-backed CPIO extraction, VFS mount, kernel heap, executable loading, process/address-space creation, syscall entry, scheduler/timer delivery, and only then PID 1/service supervision and the MORA kernel session.

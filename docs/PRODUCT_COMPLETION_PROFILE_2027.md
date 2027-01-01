# Duck OS — Product Completion Profile (2027)


> **Portfolio baseline:** [Free Toolchain and Product Quality Standard — 2027](https://github.com/Ivan-VHS/Reaper/blob/docs/free-toolchain-standard-2027/docs/FREE_TOOLCHAIN_AND_PRODUCT_QUALITY_2027.md). The shared contract owns default free toolchains, release evidence and common security gates; this profile defines the product-specific implementation.
**Product boundary:** Experimental x86_64 operating system and its applications. The operating system's product name is Duck. Keep the freestanding kernel, host tools, user-space services, desktop shell and applications as separate build/runtime boundaries.

## Primary toolchain
- Kernel and low-level ABI: freestanding C11; C++ only in explicitly hosted/user-space layers where the project contracts permit it.
- Compiler/linker: LLVM/Clang 23.1.8 (including lld) and GCC cross-toolchains; retain target-specific ABI and linker-script checks.
- Build: CMake 4.5.2 + Ninja; reproducible toolchain files and explicit target triples.
- Safe user-space components: Rust 1.101.0 where a bounded, well-defined service benefits from it; Reaper remains the canonical policy/language owner.
- Bring-up: QEMU, GDB, llvm-objdump/llvm-readobj, serial logs and boot-image inspection.

## Release gates
1. Build kernel, boot artifacts, user-space programs and desktop components as separate targets.
2. Boot the image under QEMU with a recorded machine configuration; capture serial output and assert expected boot milestones.
3. Test memory maps, allocator invariants, syscall boundaries, ELF loading, process lifecycle and scheduler transitions with isolated fixtures.
4. Validate driver ABI, package manifests and service permissions; keep kernel targets free of hosted runtime dependencies.
5. Test Mora shell/window/compositor and each shipped application as real launchable targets, not just web previews.
6. Run static analysis and sanitizers on hosted helpers; use emulator-specific diagnostics for freestanding code.
7. Produce a versioned bootable image, checksums, SBOM for included third-party components and a clean-VM boot smoke test.

## Acceptance evidence
Store exact compiler/binutils versions, target triples, QEMU machine arguments, boot logs, test results and image digest. Do not claim hardware support from an emulator-only pass; label real hardware qualification separately.

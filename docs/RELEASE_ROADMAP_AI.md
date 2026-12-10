# Dak OS — bootable operating-system release roadmap

Apply the ecosystem task-to-release workflow to DAKOS while respecting its kernel, boot, hardware, safety and host-tool boundaries.

## Delivery sequence

1. **Baseline audit:** inventory target architectures, boot path, kernel subsystems, userland, drivers, filesystem, build/image scripts, emulation tests and hardware validation.
2. **Reproducible toolchain:** pin/document compiler, linker, boot tools and dependencies; create clean build and image-generation checks with artifact hashes.
3. **Boot-to-shell vertical slice:** prove boot → kernel initialization → memory/interrupt baseline → storage or initramfs → user-mode entry/console on a declared emulator target.
4. **Kernel contracts:** harden memory-map parsing, allocation bounds, syscall/IPC, ABI, filesystem and driver interfaces with malformed-input and boundary tests.
5. **Real hardware path:** document supported devices and implement actual discovery, identity, resource negotiation, driver initialization, I/O, error recovery and telemetry where in scope. Keep emulation distinct from hardware evidence.
6. **Userland and services:** complete a coherent minimal system, package/install/update path and recovery mechanism; avoid presenting disconnected subsystem demos as a usable OS.
7. **Ecosystem integration:** define and test Pytyliki runtime/SDK and Oplag package/extension boundaries; integrate Reaper/Ventu only when host/target architecture supports it.
8. **Image and release engineering:** automated boot smoke tests, supported-target matrix, image signing/checksums, installation/recovery documentation, release notes and RC validation.

## Definition of done

A clean, reproducible image boots on the explicitly supported target, reaches the documented usable state, survives core smoke tests and has a tested recovery/installation path. State hardware coverage honestly.
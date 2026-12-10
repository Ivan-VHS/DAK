# Duck OS (repository: DAK) — Getting Started

A beginner's guide to the experimental x86_64 operating-system foundation and its host-side shells.

> **Naming:** the operating system is called **Duck**. The GitHub repository is named `DAK`. These names refer to the same project at different levels.

## 1. Understand the layers first

Duck develops several separate engineering surfaces:

- **Kernel / boot path:** experimental x86_64 early boot and native low-level contracts.
- **MORA host desktop:** a native Qt application that runs under the host operating system.
- **Browser desktop:** a local web shell for exploring the desktop experience.
- **Mobile shell:** a browser-based PWA under `mobile-dak/`.

The host desktop, browser shell, and PWA are not proof that the kernel already provides a complete user session. The currently documented early boot path validates boot metadata, initializes early structures, emits diagnostics, and stops; it is not yet a complete installable operating system.

## 2. Requirements

Requirements depend on the layer:

- Browser shell: Python 3 and a modern browser.
- Browser tests: Node.js 18+.
- Native contracts: CMake 3.21+ and a C11 compiler.
- Kernel image: Clang, LLD, Python 3, and Make.
- Native desktop: Qt 6 and the platform toolchain described in the desktop build documentation.

## 3. Preview the browser desktop

From the repository root:

```sh
python -m http.server 4173 --bind 127.0.0.1
```

Open `http://127.0.0.1:4173/desktop/`. Stop the server with Ctrl+C.

## 4. Preview the mobile PWA

Serve the repository root:

```sh
python -m http.server 8000
```

Open `http://localhost:8000/mobile-dak/`. Service-worker installation requires HTTPS or localhost. Use the browser's Add to Home Screen action to install the PWA shell.

## 5. Run available checks

Browser-shell tests:

```sh
npm test
```

Native kernel and service targets:

```sh
make -C native kernel initramfs test
```

Root native contract libraries:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

These commands build and test the targets described in the repository. They do not turn the experimental kernel into a complete OS.

## 6. Where to go next

Read [Implementation Status](docs/IMPLEMENTATION_STATUS.md), [Kernel Architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md), [Bootable Image Guide](docs/BOOTABLE_IMAGE.md), [MORA desktop](docs/DAK_DESKTOP.md), and the [Mobile shell guide](mobile-dak/README.md).

## First contribution checklist

Keep kernel and host-shell changes separate. State which layer you changed, what target was built, which tests passed, and which hardware/emulator environment was used. Never infer kernel privileges from a browser or Qt preview.

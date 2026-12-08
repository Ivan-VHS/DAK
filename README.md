# DAK — experimental x86_64 operating-system foundation and MORA shell

DAK is an experimental x86_64 operating-system project that combines an early Limine-based kernel boot path, native system contracts, a host-native MORA desktop and a touch-first mobile web shell. The kernel, host desktop and browser/PWA interfaces are separate execution surfaces; building a shell does not demonstrate kernel or device-service support.

[![DAK CI](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml)

## Project surfaces

| Surface | Current purpose | Implementation boundary |
|---|---|---|
| x86_64 boot and kernel | Limine handoff, boot information validation, early frame allocation, serial diagnostics and framebuffer output | Experimental early boot path; it does not start a complete user session |
| Native platform contracts | Boot metadata, memory and kernel invariants, interrupt descriptors, event journal and security foundations | Individually tested contracts do not imply a complete kernel service |
| MORA native desktop | Host-native Qt 6 desktop shell and application workbench | Runs as a host application, not as the DAK kernel compositor |
| Browser desktop | Local browser reference shell with app panels and shell interactions | Does not boot the kernel or execute privileged host operations |
| Mobile shell | Installable, touch-first PWA foundation under `mobile-dak/` | Browser shell only; not a native mobile OS or Android ROM |
| Reaper system policy | Versioned policy contracts for startup, memory, scheduling, IPC and services | Reference-runtime policy is not a native scheduler or privileged kernel implementation |

## Desktop and mobile previews

The images below are Chromium captures of the actual checked-in browser interfaces. They show host/browser UI only; they are not screenshots of a running DAK kernel.

<p align="center">
  <img src="assets/screenshots/dak-desktop.png" alt="DAK MORA browser desktop shell rendered from the repository desktop interface" width="100%">
</p>

<p align="center">
  <img src="assets/screenshots/dak-mobile.png" alt="DAK ANTHEM touch-first mobile PWA rendered at a phone viewport" width="390">
</p>

## Run the browser desktop shell

**Requirements:** Python 3.

From the repository root:

```sh
python -m http.server 4173 --bind 127.0.0.1
```

Open [http://127.0.0.1:4173/desktop/](http://127.0.0.1:4173/desktop/). Stop the server with `Ctrl+C`.

The shell includes the application catalogue, panels, local appearance and motion settings, and a command palette. The «Вечерний курьер» newsroom reads from the local DAK Newsroom API; it does not call publisher domains directly from the browser.

### Optional local newsroom service

In a second terminal, from the repository root:

```sh
PYTHONPATH=native/services python -m duckos_services news serve
```

The service binds to `127.0.0.1:8765`, reads public RSS/Atom feeds and keeps a local cache. The browser shell can be opened without this service; it must not substitute invented headlines for unavailable feed data.

## Install the mobile PWA shell

Serve the repository root:

```sh
python -m http.server 8000
```

Open `http://<your-host>:8000/mobile-dak/` on a phone or desktop browser. HTTPS or localhost is required for service-worker installation. Use the browser's **Add to Home Screen** action to install the shell.

The PWA provides touch-sized navigation, app search, local appearance preferences, reduced motion, a web app manifest and an offline static-asset cache. Its cards do not execute host processes, and it does not collect private user data or telemetry.

## Build and test

### JavaScript shell tests

**Requirements:** Node.js 18 or newer.

```sh
npm test
```

### Native kernel and service tests

**Requirements:** Clang and LLD (`clang` and `ld.lld`), Python 3 and Make.

```sh
make -C native kernel initramfs test
```

The kernel target builds the experimental freestanding x86_64 image. The initramfs target creates a deterministic newc CPIO archive. The test target runs the native security-foundation checks and Python tests.

### Host-native Qt desktop

**Requirements:** CMake 3.21 or newer, a C++20 compiler and Qt 6.4 or newer with Core, Gui, Widgets and Concurrent.

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel
ctest --test-dir build/desktop --output-on-failure
```

## Boot and kernel status

The experimental boot path validates Limine handoff data, initializes early boot structures, reports boot metadata, performs the currently implemented early memory work and halts. It does not start a complete desktop session or application stack.

Process management, a complete scheduler, syscall execution, virtual memory and page-table lifecycle, VFS and filesystem drivers, device enumeration, native networking, full driver loading and a complete graphics stack are not implied by the host shell or the early boot image. Consult the implementation status before treating any subsystem as available.

## Repository map

| Path | Responsibility |
|---|---|
| `kernel/` | Early kernel implementation and build |
| `foundation/` | Boot information, low-level descriptors and shared contracts |
| `native/` | Native kernel, initramfs, compositor and platform utilities |
| `desktop/` | Browser reference desktop and newsroom |
| `desktop-native/` | Qt host-native desktop |
| `mobile-dak/` | Mobile PWA and native integration scaffolding |
| `projects/` | Integrated peer project sources |
| `docs/` | Architecture, implementation status, policy and release documentation |

## Documentation

- [Architecture](docs/ARCHITECTURE.md)
- [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Implementation roadmap](docs/IMPLEMENTATION_ROADMAP.md)
- [Native platform notes](native/README.md)
- [MORA desktop](docs/DAK_DESKTOP.md)
- [Mobile shell](mobile-dak/README.md)
- [Release edition](docs/RELEASE_EDITION.md)

## Contributing and license

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing boot contracts, native ownership, desktop boundaries or release evidence. DAK is distributed under the license in [LICENSE](LICENSE); third-party components retain their own notices.


## Native boot evidence inspector

[`native-boot-evidence/`](native-boot-evidence/README.md) adds a host-side C11/Swift 6 reader for captured serial logs. It recognizes only the exact implemented `DAK_BOOT_OK stage=1` marker and flags duplicates or malformed stage claims. It is not linked into the freestanding kernel and does not infer later boot success. Run `swift test --package-path native-boot-evidence`.

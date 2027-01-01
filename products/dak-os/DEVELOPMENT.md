# DAK OS development and release lanes

## Development ownership

DAK OS work belongs in the DAK OS source roots listed in [product.v1.json](product.v1.json). Product-specific branches use `work/dak-os/<topic>`. Do not put mobile device code, mobile shell behavior or Anthem release metadata into these roots.

## Host contract verification

The isolated kernel capability/IPC/VFS contract suite can be built without a bootable target:

```sh
cmake -S src/kernel/core -B build/dak-os-kernel-contracts \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/dak-os-kernel-contracts --parallel
ctest --test-dir build/dak-os-kernel-contracts --output-on-failure
```

## Native desktop verification

The Qt desktop application has its own native build lane. On a Linux runner with the Qt 6 development packages used by the repository workflow:

```sh
cmake -S src/desktop-native -B build/dak-os-desktop \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-os-desktop --parallel
QT_QPA_PLATFORM=offscreen ctest --test-dir build/dak-os-desktop --output-on-failure
```

The repository's `.github/workflows/native-desktop.yml` is the existing cross-platform desktop build and UI-smoke lane. The separate `dak-products-parallel.yml` workflow adds a fast DAK OS kernel-contract lane; it does not replace desktop packaging or QEMU boot evidence.

## Release gates

A DAK OS release is a product-specific process. At minimum, record:

1. Source commit, toolchain, build configuration and reproducible build output.
2. Kernel/native contract tests and desktop application/UI tests.
3. Boot-image build and QEMU boot evidence for the exact image and architecture.
4. Desktop session evidence tied to the same source revision and machine profile.
5. Device/driver qualification, installer and recovery evidence for every claimed target.
6. Artifact hashes, provenance, signing and release notes.

Use the tag prefix `dak-os-v`. Do not include DAK Anthem artifacts in a DAK OS release.

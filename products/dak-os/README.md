# DAK OS

**DAK OS is the desktop operating system in this repository.** It targets desktop computers, laptops and workstations. Its graphical session is built around Mora.

DAK OS is an independent product alongside DAK Anthem. It owns its desktop boot path, kernel integration, native device and process facilities, desktop services, window/session stack, Mora shell and desktop release process. Mobile UI, phone lifecycle, radio, sensor and mobile device-porting code do not belong to this product.

## Product source map

| Area | Canonical implementation |
|---|---|
| Kernel, boot, memory, process and device foundations | `src/kernel/` and `src/DAK/kernel/` |
| DAK system policy, services and platform contracts | `src/DAK/` |
| Native compositor, session and desktop system interfaces | `src/native/desktop/` |
| Mora desktop application and native shell | `src/desktop-native/` |
| Live desktop image and session packaging | `scripts/packaging/live-build/` |
| Product manifest and engineering gates | `products/dak-os/` |

The source map preserves the existing implementation locations. The product root is the canonical place for DAK OS product-level requirements, build instructions and release gates.

## Product invariants

- Desktop and workstation behavior is implemented and tested in the DAK OS lane.
- Mora is the desktop shell; it is not part of DAK Anthem.
- Kernel mechanisms, DABI64, drivers and privileged services retain explicit trust boundaries.
- Host UI previews, host tests, kernel boot, native desktop sessions and hardware acceleration are separate evidence categories.
- DAK OS does not depend on DAK Anthem to boot, start its desktop session or produce a desktop release.
- Reusable code must be extracted to the explicit shared layer; another product's source directory is not a shared-code shortcut.

## Current maturity

The repository contains an experimental x86_64 boot/kernel foundation, host-testable native contracts and a native Mora desktop implementation. The existence of these source trees is not a claim that every device boots, that every driver is qualified or that the kernel already provides a complete interactive desktop. Use the implementation-status records and target-specific CI evidence for every maturity claim.

## Development

Start with [DEVELOPMENT.md](DEVELOPMENT.md) and [product.v1.json](product.v1.json).

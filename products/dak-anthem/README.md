# DAK Anthem

**DAK Anthem is the mobile operating system in this repository.** It is designed for smartphones and tablets as a standalone, adaptive mobile OS product—not as a music player, audio environment or desktop mode.

DAK Anthem is developed beside DAK OS in the same repository, but it has its own platform architecture, mobile system services, device profiles, build/test lane, installer and release process. It does not inherit the DAK OS desktop shell, desktop window manager or x86_64 boot path.

## Product source map

| Area | Canonical implementation |
|---|---|
| Mobile OS contracts, policy and device-delivery profiles | `src/mobile-os/` |
| Mobile OS native C11 policy/runtime | `src/mobile-os/native/` |
| Mobile OS bring-up, AnthemBus and Linux OS track | `src/mobile-dak/os/` |
| Android integration shell and mobile companion | `src/mobile-dak/android/` |
| Mobile PWA shell, visual system, installer and app catalogue | `src/mobile-dak/` |
| Product manifest and engineering gates | `products/dak-anthem/` |

The Android shell and PWA are delivery/integration surfaces. They are not evidence that the Linux/ARM64 mobile OS has a bootable image, a device-qualified kernel or production hardware services.

## Product invariants

- Smartphone and tablet form factors are first-class targets.
- Mobile layout, posture, rotation, touch, accessibility, battery/thermal policy and mobile lifecycle are owned by DAK Anthem.
- The Linux/ARM64 mobile OS track is distinct from DAK OS's x86_64 desktop kernel.
- Android compatibility code is an integration target, not the identity or architecture of the whole product.
- A specific phone model, SoC, boot chain, vendor source/licensing and recovery path must be qualified before device-specific firmware or flashing support is claimed.
- No audio/DSP product identity is assigned to DAK Anthem. Audio engines and creative DSP remain separately owned components.
- DAK Anthem does not depend on the Mora desktop shell to boot or operate.

## Current maturity

The repository already contains a mobile C11 policy/runtime foundation, AnthemBus framing and transport contracts, mobile device-delivery contracts, an Android companion and a PWA shell. The Linux/ARM64 operating-system track is not yet a bootable mobile release: no reference handset is selected, and the complete mobile kernel/device tree, boot chain, hardware services, signed image, OTA and physical-device qualification remain release gates.

Do not conflate source presence, host CTest success, Android app launch, a PWA preview and a booted mobile OS. They are different milestones and need separate evidence.

## Development

Start with [DEVELOPMENT.md](DEVELOPMENT.md) and [product.v1.json](product.v1.json).

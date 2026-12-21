# DAK ANTHEM Release Gates

A product milestone is complete only when its evidence is attached. Do not use the UI prototype as evidence of OS or hardware support.

## Required stages
- [ ] Product name DAK ANTHEM is consistent in manifest, launcher, documentation and package metadata; BLACKLINE is the design system.
- [ ] Contract/schema compatibility check and peer adapter status review.
- [ ] Android release build with pinned toolchain, dependency verification and clean runner.
- [ ] Unit tests, instrumentation tests, emulator install/launch, rotation, process death, offline and low-memory tests.
- [ ] At least one declared physical Android device/API combination smoke-tested.
- [ ] Permission review: minimum permissions; runtime consent; revoke/revoke-session behavior.
- [ ] Capability broker threat tests: malformed/oversized input, ungranted/unknown capability, replay/stale epoch, host disconnect and invalid response.
- [ ] Accessibility: TalkBack labels/order, contrast, large font, keyboard/switch access, touch targets.
- [ ] Signed APK/AAB from protected release secrets; no debug key in release.
- [ ] SHA-256, SBOM, build provenance, source commit and toolchain metadata.
- [ ] Install/update/uninstall, data migration, rollback and recovery instructions.
- [ ] Privacy statement, data retention/export/deletion policy, support and known limitations.
- [ ] Release notes and reproducible release evidence; signed artifacts attached to release.

## OS / firmware claims
A mobile companion APK is not a bootable OS. Any Android fork, boot image, recovery, kernel, HAL, radio/driver or bootloader integration requires separate target-device definitions, source licensing review, reproducible image build, verified boot/signing chain, recovery/rollback procedure and physical-device evidence. No release label may claim these without that evidence.

## Status at this commit
PWA shell and Android preview scaffold; contracts and test scaffolding. Not yet a verified signed release, native service integration or bootable mobile OS.

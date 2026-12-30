# Release checklist

A successful local build is not, by itself, proof that every platform is production-ready.

- [ ] Review the project manifest and every command argv.
- [ ] Confirm target maturity and supported platform/architecture.
- [ ] Run unit and integration tests on the release candidate.
- [ ] Run clean-checkout builds on native runners for each supported OS/architecture.
- [ ] Verify outputs in a clean machine/VM without developer SDKs.
- [ ] Generate and inspect SHA-256 file manifest.
- [ ] Generate SBOM and license/dependency/security scans.
- [ ] Sign Windows/macOS release artifacts using externally managed credentials.
- [ ] Validate install, update, rollback and uninstall paths.
- [ ] Confirm package excludes `.env`, credentials, private keys, tests and caches.
- [ ] Prepare changelog, support notes and known limitations.
- [ ] Publish only after required CI gates pass and a reviewer approves.

Platform-specific outputs not implemented by this initial release (MSI/MSIX, Inno Setup/NSIS, macOS notarized DMG/PKG, AppImage/DEB/RPM/Flatpak, Android/iOS, WASM and Docker) must be marked PARTIAL or NOT IMPLEMENTED until their native build and clean-install tests are added.

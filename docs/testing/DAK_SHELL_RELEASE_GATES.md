# DAK Shell release qualification gates

**Current state:** implementation and build pipeline prepared; no public DAK Shell release is authorized by this document.

| Level | Required evidence | State |
|---|---|---|
| 1 — Unit and artifact integrity | JSON token validation; 12 generated platform resources; Android resource parity; desktop CTest; Android launcher unit tests; package tree/catalog validation; SHA-256 manifest | Automated checks added; first hosted CI run pending |
| 2 — Integration and stability | Clean Windows 10/11, Ubuntu, Fedora, Arch, macOS 12+ and Android 12/13/14 installs; full theme application; crash/memory/CPU monitoring; 24-hour continuous run | NOT RUN — physical/clean-machine evidence required |
| 3 — Compatibility | Intel/AMD/Apple Silicon, NVIDIA/AMD/Intel graphics where relevant, RAM tiers, 1366×768–8K, 100–300% DPI, multiple displays and Android screen sizes | NOT RUN — matrix and hardware evidence required |
| 4 — User acceptance | Closed beta with at least 50 testers, accessibility review, structured usability and visual feedback, critical-issue closure | NOT RUN — community cohort not assembled |
| 5 — Performance | Startup time, animation frame rate, CPU/RAM usage, long-session drift and mobile/laptop battery impact against a documented baseline | NOT RUN — benchmark capture required |

## Platform-specific blockers

- Android APK is debug-signed only. Production signing, key custody, Play Store/F-Droid compliance and physical-device tests are not complete.
- macOS archive is unsigned and not notarized. Developer ID signing and notarization are required before general distribution.
- Windows archive is not Authenticode-signed. A trusted signing certificate is required before production distribution.
- Linux archive is portable but uses system Qt 6 runtime libraries; distro-specific .deb/.rpm/AppImage/Flatpak packages are not in this first build lane.
- Wallpaper, icon, cursor and sound packs are not yet a complete per-platform asset release. Do not imply those assets are included in the preview archives.
- Optional Cloudflare R2/Backblaze B2/S3 mirrors are not configured. GitHub Releases remains the only intended distribution origin.

## Publication safety

The GitHub Actions release job is guarded by the repository variable `DAK_SHELL_RELEASE_QA_COMPLETE=true` and uses a GitHub Actions environment named `dak-shell-release`. Before enabling the variable, a repository administrator must configure that environment with required reviewers and any needed deployment protection rules; the environment name alone does not enforce approval. Leave the variable unset until evidence for Levels 1–5 and platform signing/compliance has been reviewed. Build artifacts may be produced by CI before publication, but no public release is considered approved merely because compilation succeeds.

Required evidence should be checked into this folder with timestamp, exact OS/build, hardware model, test command, result, logs and reviewer. Failed criteria must remain visible; do not convert a pending test into PASS by inference.
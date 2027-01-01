# DAK Appearance Suite

The shared Mora appearance system contains three DAK themes: **Signal Gold**, **Ivory** and **Blackline**. The canonical, versioned contract is stored in `distribution/dak-appearance-theme-contract.v1.json`.

## Downloads

- [Source bundle ZIP](https://github.com/Ivan-VHS/DAK/releases/download/appearance-v1.0.0/DAK-Appearance-Suite-v1.0.0-source.zip)
- [All platform packages and SHA256SUMS](https://github.com/Ivan-VHS/DAK/releases/tag/appearance-v1.0.0)

The release workflow creates packages from files already tracked in this repository, tests the theme and PWA contracts on Linux, Windows, macOS and Android-compatible web entry points, tests ZIP integrity, and publishes only after all required jobs pass.

## Platform scope

- **DAK OS:** native Mora Qt/QSS theme resources and design tokens.
- **Windows:** shared DAK palette and desktop workspace resources; this pack does not replace Explorer or system shell.
- **Linux:** GTK/KDE-compatible design tokens plus native Mora QSS resources; compositor and desktop-session changes remain separate.
- **macOS:** shared palette and desktop workspace resources; Finder and WindowServer are not replaced.
- **Android:** installable DAK mobile PWA shell, added to the home screen from a supported browser. This is not an APK, Android ROM or DAK Anthem image.
- **Desktop web:** responsive DAK workspace/PWA resources.

All packs are preview resources. Verify the SHA256 checksum after downloading and review the platform notes before applying.

# DAK ANTHEM installer portal

The installer portal is a small, dependency-free PWA entry page at `/mobile-dak/install.html`. It uses the DAK black, white and yellow identity and contains no remote fonts, scripts or runtime asset requests.

## Install behavior

- Android browsers that expose `beforeinstallprompt` receive the native browser installation prompt.
- iPhone and iPad users receive the Safari **Share → Add to Home Screen** flow.
- Other browsers receive their general install / home-screen instructions.
- When the page is already running as an installed standalone app, the main action opens `blackline.html`.
- The service worker caches the installer page and its local assets for repeat visits.

## Platform boundary

This is an installable web application (PWA), not a native firmware flasher, Android ROM, iOS system installer or privileged device manager. It does not request root access, modify the phone's operating system or install a native APK on iOS. Installation requires a secure HTTPS origin (localhost is allowed for development).

## Checks

Run the focused static contract tests with:

```sh
npm run test:installer
```

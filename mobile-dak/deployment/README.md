# DAK and DAK ANTHEM device artifacts

This directory defines the published preview artifact names consumed by Reaper's
DAK Deploy downloader.

| Artifact | Channel | Target |
|---|---|---|
| DAK-Stage1-x86_64.iso | Experimental boot image | x86_64 PC |
| DAK-ANTHEM-pwa.zip | Installable browser app | iOS/iPadOS, Android and desktop browsers that support PWA installation |
| DAK-ANTHEM-android-debug-universal.apk | Native Android debug preview | Android API 26+, arm64-v8a or x86_64 |

The release workflow is .github/workflows/dak-device-artifacts.yml.
It runs the actual DAK ISO build script, packages the PWA with its adjacent
shared CSS directories, and builds the existing Android Gradle project.

## Important boundaries

- The ISO is an experimental DAK Stage 1 image, not a complete desktop OS installer.
- The PWA is a browser application shell. It does not replace iOS or Android.
- The APK is a debug-signed preview, not a production-signed Play Store package.
- The Android build is restricted to the project's declared ABIs and minSdk.
- Every published preview is a GitHub prerelease. No device is flashed or modified.
- Release assets must expose GitHub's SHA-256 asset digest before Reaper's
  downloader will offer them.
